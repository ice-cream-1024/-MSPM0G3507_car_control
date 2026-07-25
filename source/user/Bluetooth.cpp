#include "Bluetooth.h"
#include "TuningConfig.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
char rxBuffer[BLUETOOTH_RX_BUFFER_SIZE];
uint16_t rxIndex = 0;
bool receiving = false;

bool isSliderIndexValid(const char *name)
{
    if (name == nullptr || name[0] == '\0' || name[1] != '\0') {
        return false;
    }
    return name[0] >= '1' && name[0] <= '9';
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

    // 绘图数据固定保留两位小数，方便同时观察目标值和实际值的细微变化。
    std::snprintf(buffer, sizeof(buffer), "%ld.%02ld", static_cast<long>(integer), static_cast<long>(fraction));

    Bluetooth::send(buffer);
}
}

void Bluetooth::init()
{
    rxIndex = 0;
    receiving = false;

    uint8_t ch;
    while (DL_UART_receiveDataCheck(Bluetooth_INST, &ch)) {
        // 清掉上电前 FIFO 里可能残留的数据。
    }
}

void Bluetooth::inject()
{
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

    // 把当前串口 FIFO 里已有的数据全部读出来；没有数据时会立刻返回，不会阻塞任务。
    while (DL_UART_receiveDataCheck(Bluetooth_INST, &ch)) {
        if (ch == '[') {
            receiving = true;
            rxIndex = 0;
            continue;
        }

        // 没收到 '[' 之前的杂字符全部丢掉。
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
            // 包太长，丢弃这一包，等待下一次 '[' 重新开始。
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

    // 收到什么完整包就回传什么完整包，方便先确认手机 -> 蓝牙 -> 单片机链路正常。
    // 例如收到 [slider,1,12.3]，回传 [slider,1,12.3]\r\n。
    send("[");
    send(packet);
    send("]\r\n");

    // 使用 strtok 解析逗号分隔的数据。
    // 注意：strtok 会把 packet 里的逗号改成 '\0'，所以原样回传必须放在解析前。
    char *tag = std::strtok(packet, ",");

    if (tag == nullptr) {
        return;
    }

    if (std::strcmp(tag, "key") == 0) {
        char *name = std::strtok(nullptr, ",");
        char *action = std::strtok(nullptr, ",");

        if (name && action) {
            // 按键包格式：[key,编号,动作]
            // 例：[key,1,up]、[key,2,down]
            // 当前只做原样回传，不在这里加启动/停车逻辑。
            (void) name;
            (void) action;
        }
    } else if (std::strcmp(tag, "slider") == 0) {
        char *name = std::strtok(nullptr, ",");
        char *value = std::strtok(nullptr, ",");

        if (isSliderIndexValid(name) && value) {
            const uint8_t index = static_cast<uint8_t>(name[0] - '0');
            const float sliderValue = static_cast<float>(std::atof(value));

            // 滑块包格式：[slider,编号,数值]，这里只把数值保存到 Tuning。
            switch (index) {
                case 1: Tuning::bluetoothSlider1 = sliderValue; break;
                case 2: Tuning::bluetoothSlider2 = sliderValue; break;
                case 3: Tuning::bluetoothSlider3 = sliderValue; break;
                case 4: Tuning::bluetoothSlider4 = sliderValue; break;
                case 5: Tuning::bluetoothSlider5 = sliderValue; break;
                case 6: Tuning::bluetoothSlider6 = sliderValue; break;
                case 7: Tuning::bluetoothSlider7 = sliderValue; break;
                case 8: Tuning::bluetoothSlider8 = sliderValue; break;
                case 9: Tuning::bluetoothSlider9 = sliderValue; break;
                default: break;
            }
        }
    } else if (std::strcmp(tag, "joystick") == 0) {
        char *lhText = std::strtok(nullptr, ",");
        char *lvText = std::strtok(nullptr, ",");
        char *rhText = std::strtok(nullptr, ",");
        char *rvText = std::strtok(nullptr, ",");

        if (lhText && lvText && rhText && rvText) {
            const float diff = static_cast<float>(std::atof(lhText));
            const float speed = static_cast<float>(std::atof(lvText));
            const float rh = static_cast<float>(std::atof(rhText));
            const float rv = static_cast<float>(std::atof(rvText));

            // 摇杆包格式：[joystick,lh,lv,rh,rv]。
            // 这里只把数据保存到 Tuning，不真正控制电机。
            Tuning::bluetoothJoystickDiff = diff;
            Tuning::bluetoothJoystickSpeed = speed;
            Tuning::bluetoothJoystickRh = rh;
            Tuning::bluetoothJoystickRv = rv;
        }
    }
}




