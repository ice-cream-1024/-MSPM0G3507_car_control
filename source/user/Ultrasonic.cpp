#include "Ultrasonic.h"

#include "TypeCUart.h"

namespace {
constexpr uint32_t TRIG_PULSE_US = 10U;
constexpr uint32_t ECHO_START_TIMEOUT_US = 30000U;
constexpr uint32_t ECHO_HIGH_TIMEOUT_US = 30000U;

uint32_t lastEchoTimeUs = 0U;
float lastDistanceCm = 0.0f;
bool lastValid = false;
Ultrasonic::Status lastStatus = Ultrasonic::Status::Idle;

void delayUs(uint32_t us)
{
    delay_cycles((CPUCLK_FREQ / 1000000U) * us);
}

bool readEcho()
{
    return DL_GPIO_readPins(Ultrasonic_PORT, Ultrasonic_Echo_PIN) != 0U;
}
}

void Ultrasonic::init()
{
    lastEchoTimeUs = 0U;
    lastDistanceCm = 0.0f;
    lastValid = false;
    lastStatus = Status::Idle;
    DL_GPIO_clearPins(Ultrasonic_PORT, Ultrasonic_Trig_PIN);
}

void Ultrasonic::inject()
{
}

bool Ultrasonic::measure()
{
    lastValid = false;

    DL_GPIO_clearPins(Ultrasonic_PORT, Ultrasonic_Trig_PIN);
    delayUs(2U);
    DL_GPIO_setPins(Ultrasonic_PORT, Ultrasonic_Trig_PIN);
    delayUs(TRIG_PULSE_US);
    DL_GPIO_clearPins(Ultrasonic_PORT, Ultrasonic_Trig_PIN);

    uint32_t waitUs = 0U;
    while (!readEcho()) {
        if (++waitUs >= ECHO_START_TIMEOUT_US) {
            lastEchoTimeUs = 0U;
            lastStatus = Status::EchoLowTimeout;
            return false;
        }
        delayUs(1U);
    }

    uint32_t highUs = 0U;
    while (readEcho()) {
        if (++highUs >= ECHO_HIGH_TIMEOUT_US) {
            lastEchoTimeUs = highUs;
            lastStatus = Status::EchoHighTimeout;
            return false;
        }
        delayUs(1U);
    }

    lastEchoTimeUs = highUs;
    lastDistanceCm = static_cast<float>(lastEchoTimeUs) / 58.0f;
    lastValid = true;
    lastStatus = Status::Ok;
    return true;
}

float Ultrasonic::distanceCm()
{
    return lastDistanceCm;
}

float Ultrasonic::distanceMm()
{
    return lastDistanceCm * 10.0f;
}

uint32_t Ultrasonic::echoTimeUs()
{
    return lastEchoTimeUs;
}

bool Ultrasonic::isValid()
{
    return lastValid;
}

Ultrasonic::Status Ultrasonic::status()
{
    return lastStatus;
}

uint8_t Ultrasonic::echoLevel()
{
    return readEcho() ? 1U : 0U;
}

const char *Ultrasonic::statusText()
{
    switch (lastStatus) {
        case Status::Ok: return "OK";
        case Status::EchoLowTimeout: return "LOW";
        case Status::EchoHighTimeout: return "HIGH";
        case Status::Idle:
        default: return "IDLE";
    }
}

void Ultrasonic::sendDebug()
{
    if (!lastValid) {
        TypeCUart::send("ultrasonic:");
        TypeCUart::send(statusText());
        TypeCUart::send(",echoLevel:");
        TypeCUart::sendInt(static_cast<int32_t>(echoLevel()));
        TypeCUart::sendLine("");
        return;
    }

    TypeCUart::send("ultrasonic:");
    TypeCUart::sendFloat(lastDistanceCm, 2);
    TypeCUart::send("cm,echo:");
    TypeCUart::sendInt(static_cast<int32_t>(lastEchoTimeUs));
    TypeCUart::sendLine("us");
}
