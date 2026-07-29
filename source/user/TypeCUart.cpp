#include "TypeCUart.h"

#include <cmath>
#include <cstring>

namespace {
char rxLineBuffer[64]{};
uint16_t rxLineLength = 0U;
}

void TypeCUart::init()
{
    rxLineLength = 0U;

    // 当前采用任务轮询接收，关闭 SysConfig 为 UART0 打开的 RX 中断，
    // 避免没有专用 UART0_IRQHandler 时进入默认中断处理函数。
    DL_UART_Main_disableInterrupt(PRINTF_INST, DL_UART_MAIN_INTERRUPT_RX);
    NVIC_DisableIRQ(PRINTF_INST_INT_IRQN);
    DL_UART_Main_clearInterruptStatus(PRINTF_INST, DL_UART_MAIN_INTERRUPT_RX);

    uint8_t byte = 0U;
    while (DL_UART_receiveDataCheck(PRINTF_INST, &byte)) {
        // 清理上电前 UART0 FIFO 中残留的字节。
    }
}

void TypeCUart::inject()
{
}

void TypeCUart::send(const char *str)
{
    if (str == nullptr) {
        return;
    }

    send(reinterpret_cast<const uint8_t *>(str), static_cast<uint16_t>(std::strlen(str)));
}

void TypeCUart::send(const uint8_t *data, uint16_t len)
{
    if (data == nullptr) {
        return;
    }

    for (uint16_t i = 0; i < len; ++i) {
        DL_UART_transmitDataBlocking(PRINTF_INST, data[i]);
    }
}

void TypeCUart::sendLine(const char *str)
{
    send(str);
    send("\r\n");
}

void TypeCUart::sendInt(int32_t value)
{
    char buffer[12];
    uint8_t index = 0;
    uint32_t number;

    if (value < 0) {
        buffer[index++] = '-';
        number = static_cast<uint32_t>(-value);
    } else {
        number = static_cast<uint32_t>(value);
    }

    char digits[10];
    uint8_t digitCount = 0;

    do {
        digits[digitCount++] = static_cast<char>('0' + (number % 10U));
        number /= 10U;
    } while (number != 0U);

    while (digitCount > 0U) {
        buffer[index++] = digits[--digitCount];
    }

    send(reinterpret_cast<const uint8_t *>(buffer), index);
}

void TypeCUart::sendFloat(float value, uint8_t decimals)
{
    if (decimals > 6U) {
        decimals = 6U;
    }

    if (value < 0.0f) {
        send("-");
        value = -value;
    }

    int32_t integer = static_cast<int32_t>(value);
    float fraction = value - static_cast<float>(integer);

    uint32_t scale = 1U;
    for (uint8_t i = 0; i < decimals; ++i) {
        scale *= 10U;
    }

    uint32_t fractionValue = static_cast<uint32_t>(fraction * static_cast<float>(scale) + 0.5f);
    if (fractionValue >= scale) {
        ++integer;
        fractionValue -= scale;
    }

    sendInt(integer);

    if (decimals == 0U) {
        return;
    }

    send(".");

    uint32_t divisor = scale / 10U;
    while (divisor > 0U) {
        uint8_t digit = static_cast<uint8_t>(fractionValue / divisor);
        uint8_t ch = static_cast<uint8_t>('0' + digit);
        send(&ch, 1);
        fractionValue %= divisor;
        divisor /= 10U;
    }
}

bool TypeCUart::receiveLine(char *buffer, uint16_t capacity)
{
    if (buffer == nullptr || capacity == 0U) {
        return false;
    }

    uint8_t byte = 0U;
    while (DL_UART_receiveDataCheck(PRINTF_INST, &byte)) {
        if (byte == '\r' || byte == '\n') {
            if (rxLineLength == 0U) {
                continue;
            }

            const uint16_t copyLength =
                rxLineLength < capacity - 1U ? rxLineLength : capacity - 1U;
            std::memcpy(buffer, rxLineBuffer, copyLength);
            buffer[copyLength] = '\0';
            rxLineLength = 0U;
            return true;
        }

        if (byte < 0x20U || byte > 0x7EU) {
            continue;
        }

        if (rxLineLength < sizeof(rxLineBuffer) - 1U) {
            rxLineBuffer[rxLineLength++] = static_cast<char>(byte);
        } else {
            // 超长命令丢弃，等待下一次回车重新开始。
            rxLineLength = 0U;
        }
    }

    return false;
}

bool TypeCUart::receiveByte(uint8_t *byte)
{
    if (byte == nullptr) {
        return false;
    }
    return DL_UART_receiveDataCheck(PRINTF_INST, byte);
}
