#include "Bluetooth.h"
#include "TuningConfig.h"

#include <FreeRTOS.h>
#include <task.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>

namespace {
char rxBuffer[BLUETOOTH_RX_BUFFER_SIZE];
uint16_t rxIndex = 0;
bool receiving = false;
char pendingSliderValue[24] = {};
uint8_t pendingSliderIndex = 0;
volatile bool pendingSliderAck = false;
TickType_t lastSliderAckTick = 0U;
constexpr TickType_t kSliderAckIntervalTicks = pdMS_TO_TICKS(50U);

char *trim(char *text)
{
    if (text == nullptr) {
        return nullptr;
    }

    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') {
        ++text;
    }

    char *end = text + std::strlen(text);
    while (end > text) {
        const char ch = *(end - 1);
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
            break;
        }
        --end;
    }
    *end = '\0';

    return text;
}

bool isSliderIndexValid(const char *name)
{
    if (name == nullptr || name[0] == '\0' || name[1] != '\0') {
        return false;
    }
    return name[0] >= '1' && name[0] <= '9';
}

void saveSliderValue(uint8_t index, float value)
{
    switch (index) {
        case 1: Tuning::bluetoothSlider1 = value; break;
        case 2: Tuning::bluetoothSlider2 = value; break;
        case 3: Tuning::bluetoothSlider3 = value; break;
        case 4: Tuning::bluetoothSlider4 = value; break;
        case 5: Tuning::bluetoothSlider5 = value; break;
        case 6: Tuning::bluetoothSlider6 = value; break;
        case 7: Tuning::bluetoothSlider7 = value; break;
        case 8: Tuning::bluetoothSlider8 = value; break;
        case 9: Tuning::bluetoothSlider9 = value; break;
        default: break;
    }
}

void sendLine(const char *text)
{
    Bluetooth::send(text);
    Bluetooth::send("\r\n");
}

void sendFixed2(float value)
{
    int32_t scaled = static_cast<int32_t>(value * 100.0f + (value >= 0.0f ? 0.5f : -0.5f));

    if (scaled < 0) {
        Bluetooth::send("-");
        scaled = -scaled;
    }

    const int32_t integer = scaled / 100;
    const int32_t fraction = scaled % 100;
    char buffer[16];

    std::snprintf(buffer, sizeof(buffer), "%ld.%02ld", static_cast<long>(integer), static_cast<long>(fraction));
    Bluetooth::send(buffer);
}
bool parseFloatStrict(const char *text, float &value)
{
    if (text == nullptr || *text == '\0') {
        return false;
    }

    char *end = nullptr;
    const float parsed = std::strtof(text, &end);
    if (end == text) {
        return false;
    }

    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') {
        ++end;
    }
    if (*end != '\0' || !std::isfinite(parsed)) {
        return false;
    }

    value = parsed;
    return true;
}
}

void Bluetooth::init()
{
    rxIndex = 0;
    receiving = false;
    lastSliderAckTick = 0U;

    uint8_t ch;
    while (DL_UART_receiveDataCheck(Bluetooth_INST, &ch)) {
        // 清掉上电前 FIFO 里可能残留的数据。
    }
}

void Bluetooth::inject()
{
}

void Bluetooth::sendPendingSliderAck()
{
    const TickType_t now = xTaskGetTickCount();
    if ((now - lastSliderAckTick) < kSliderAckIntervalTicks) {
        return;
    }

    char value[sizeof(pendingSliderValue)] = {};
    uint8_t index = 0;
    bool hasPendingAck = false;

    taskENTER_CRITICAL();
    if (pendingSliderAck) {
        hasPendingAck = true;
        index = pendingSliderIndex;
        std::strncpy(value, pendingSliderValue, sizeof(value) - 1U);
        value[sizeof(value) - 1U] = '\0';
        pendingSliderAck = false;
    }
    taskEXIT_CRITICAL();

    if (hasPendingAck) {
        lastSliderAckTick = now;
        char ack[40];
        std::snprintf(ack, sizeof(ack), "S%u:%s", static_cast<unsigned>(index), value);
        sendLine(ack);
    }
}

void Bluetooth::send(const char *str)
{
    if (str == nullptr) {
        return;
    }

    send(reinterpret_cast<const uint8_t *>(str), static_cast<uint16_t>(std::strlen(str)));
}

void Bluetooth::send(const uint8_t *data, uint16_t len)
{
    if (data == nullptr) {
        return;
    }

    for (uint16_t i = 0; i < len; ++i) {
        DL_UART_transmitDataBlocking(Bluetooth_INST, data[i]);
    }
}

void Bluetooth::sendPlot(float value)
{
    const float values[1] = {value};
    sendPlot(values, 1);
}

void Bluetooth::sendPlot(float value1, float value2)
{
    const float values[2] = {value1, value2};
    sendPlot(values, 2);
}

void Bluetooth::sendPlot(float value1, float value2, float value3)
{
    const float values[3] = {value1, value2, value3};
    sendPlot(values, 3);
}

void Bluetooth::sendPlot(const float *values, uint8_t count)
{
    if (values == nullptr || count == 0) {
        return;
    }

    Bluetooth::send("[plot");
    for (uint8_t i = 0; i < count; ++i) {
        Bluetooth::send(",");
        sendFixed2(values[i]);
    }
    Bluetooth::send("]\r\n");
}

void Bluetooth::process()
{
    uint8_t ch;

    while (DL_UART_receiveDataCheck(Bluetooth_INST, &ch)) {
        if (ch == '[') {
            receiving = true;
            rxIndex = 0;
            continue;
        }

        if (!receiving) {
            continue;
        }

        if (ch == ']') {
            rxBuffer[rxIndex] = '\0';
            receiving = false;
            processPacket(rxBuffer);
            rxIndex = 0;
            continue;
        }

        if (rxIndex < BLUETOOTH_RX_BUFFER_SIZE - 1) {
            rxBuffer[rxIndex++] = static_cast<char>(ch);
        } else {
            receiving = false;
            rxIndex = 0;
        }
    }
}

void Bluetooth::processPacket(char *packet)
{
    if (packet == nullptr) {
        return;
    }

    char *tag = trim(std::strtok(packet, ","));

    if (tag == nullptr) {
        return;
    }

    if (std::strcmp(tag, "key") == 0) {
        char *name = trim(std::strtok(nullptr, ","));
        char *action = trim(std::strtok(nullptr, ","));

        if (name && action) {
            char ack[24];
            if (std::strcmp(action, "up") == 0) {
                std::snprintf(ack, sizeof(ack), "K%sUP", name);
            } else if (std::strcmp(action, "down") == 0) {
                std::snprintf(ack, sizeof(ack), "K%sDOWN", name);
            } else {
                std::snprintf(ack, sizeof(ack), "K%s:%s", name, action);
            }
            sendLine(ack);
        }
    } else if (std::strcmp(tag, "slider") == 0) {
        char *name = trim(std::strtok(nullptr, ","));
        char *value = trim(std::strtok(nullptr, ","));
        float sliderValue = 0.0f;

        if (isSliderIndexValid(name) && parseFloatStrict(value, sliderValue)) {
            const uint8_t index = static_cast<uint8_t>(name[0] - '0');
            saveSliderValue(index, sliderValue);

            char sliderText[sizeof(pendingSliderValue)];
            std::snprintf(sliderText, sizeof(sliderText), "%s", value);
            taskENTER_CRITICAL();
            pendingSliderIndex = index;
            std::strncpy(pendingSliderValue, sliderText, sizeof(pendingSliderValue) - 1U);
            pendingSliderValue[sizeof(pendingSliderValue) - 1U] = '\0';
            pendingSliderAck = true;
            taskEXIT_CRITICAL();
        }
    } else if (std::strcmp(tag, "joystick") == 0) {
        char *lhText = trim(std::strtok(nullptr, ","));
        char *lvText = trim(std::strtok(nullptr, ","));
        char *rhText = trim(std::strtok(nullptr, ","));
        char *rvText = trim(std::strtok(nullptr, ","));

        char *extraText = trim(std::strtok(nullptr, ","));
        float lh = 0.0f;
        float lv = 0.0f;
        float rh = 0.0f;
        float rv = 0.0f;

        if (extraText == nullptr &&
            parseFloatStrict(lhText, lh) &&
            parseFloatStrict(lvText, lv) &&
            parseFloatStrict(rhText, rh) &&
            parseFloatStrict(rvText, rv)) {
            Tuning::bluetoothJoystickDiff = lh;
            Tuning::bluetoothJoystickSpeed = lv;
            Tuning::bluetoothJoystickRh = rh;
            Tuning::bluetoothJoystickRv = rv;

            // 只有四个字段完整且为合法数字时，才更新摇杆数据。
        }
    }
}

