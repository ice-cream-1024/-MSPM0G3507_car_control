#include "TypeCUart.h"

#include <cmath>
#include <cstring>

void TypeCUart::init()
{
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
