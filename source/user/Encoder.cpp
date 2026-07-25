#include "../../include/user/Encoder.h"

namespace {
volatile int64_t leftPulseCount = 0;
volatile int64_t rightPulseCount = 0;
volatile int64_t leftTotalPulseCount = 0;
volatile int64_t rightTotalPulseCount = 0;

constexpr int8_t LEFT_ENCODER_SIGN = -1;
constexpr int8_t RIGHT_ENCODER_SIGN = 1;

uint32_t lockIrq() {
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

void unlockIrq(const uint32_t primask) {
    if (primask == 0U) {
        __enable_irq();
    }
}
} // namespace

void Encoder::init() {
    reset();
    resetTotal();
    DL_GPIO_clearInterruptStatus(Encoder_LeftA_PORT, Encoder_LeftA_PIN | Encoder_RightA_PIN);
    DL_GPIO_enableInterrupt(Encoder_LeftA_PORT, Encoder_LeftA_PIN | Encoder_RightA_PIN);
    NVIC_EnableIRQ(GPIOA_INT_IRQn);
}

void Encoder::

inject() {}

int64_t Encoder::getLeft() {
    const uint32_t primask = lockIrq();
    const int64_t count = leftPulseCount;
    leftPulseCount = 0;
    unlockIrq(primask);

    return count * LEFT_ENCODER_SIGN;
}

int64_t Encoder::getRight() {
    const uint32_t primask = lockIrq();
    const int64_t count = rightPulseCount;
    rightPulseCount = 0;
    unlockIrq(primask);

    return count * RIGHT_ENCODER_SIGN;
}

void Encoder::reset() {
    const uint32_t primask = lockIrq();
    leftPulseCount = 0;
    rightPulseCount = 0;
    unlockIrq(primask);
}

int64_t Encoder::getLeftTotal() {
    const uint32_t primask = lockIrq();
    const int64_t count = leftTotalPulseCount;
    unlockIrq(primask);

    return count * LEFT_ENCODER_SIGN;
}

int64_t Encoder::getRightTotal() {
    const uint32_t primask = lockIrq();
    const int64_t count = rightTotalPulseCount;
    unlockIrq(primask);

    return count * RIGHT_ENCODER_SIGN;
}

int64_t Encoder::getAverageTotal() {
    const uint32_t primask = lockIrq();
    const int64_t left = leftTotalPulseCount * LEFT_ENCODER_SIGN;
    const int64_t right = rightTotalPulseCount * RIGHT_ENCODER_SIGN;
    unlockIrq(primask);

    return (left + right) / 2;
}

void Encoder::resetTotal() {
    const uint32_t primask = lockIrq();
    leftTotalPulseCount = 0;
    rightTotalPulseCount = 0;
    unlockIrq(primask);
}

extern "C" void GROUP1_IRQHandler(void) {
    const uint32_t gpioAInterrupts = DL_GPIO_getEnabledInterruptStatus(GPIOA, 0xFFFFFFFFU);

    if ((gpioAInterrupts & Encoder_LeftA_PIN) != 0U) {
        const int64_t pulse = (DL_GPIO_readPins(Encoder_LeftB_PORT, Encoder_LeftB_PIN) != 0U) ? 1 : -1;
        leftPulseCount += pulse;
        leftTotalPulseCount += pulse;
    }

    if ((gpioAInterrupts & Encoder_RightA_PIN) != 0U) {
        const int64_t pulse = (DL_GPIO_readPins(Encoder_RightB_PORT, Encoder_RightB_PIN) != 0U) ? 1 : -1;
        rightPulseCount += pulse;
        rightTotalPulseCount += pulse;
    }

    if (gpioAInterrupts != 0U) {
        DL_GPIO_clearInterruptStatus(GPIOA, gpioAInterrupts);
    }

    const uint32_t gpioBInterrupts = DL_GPIO_getEnabledInterruptStatus(GPIOB, 0xFFFFFFFFU);
    if (gpioBInterrupts != 0U) {
        DL_GPIO_clearInterruptStatus(GPIOB, gpioBInterrupts);
    }
}
