#include "../../include/user/Encoder.h"

namespace {
volatile int32_t leftPulseCount = 0;
volatile int32_t rightPulseCount = 0;

constexpr int8_t LEFT_ENCODER_SIGN = -1;
constexpr int8_t RIGHT_ENCODER_SIGN = 1;

int16_t clampToInt16(const int32_t value) {
    if (value > 32767) {
        return 32767;
    }
    if (value < -32768) {
        return -32768;
    }
    return static_cast<int16_t>(value);
}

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
    DL_GPIO_clearInterruptStatus(Encoder_LeftA_PORT, Encoder_LeftA_PIN | Encoder_RightA_PIN);
    DL_GPIO_enableInterrupt(Encoder_LeftA_PORT, Encoder_LeftA_PIN | Encoder_RightA_PIN);
    NVIC_EnableIRQ(GPIOA_INT_IRQn);
}

void Encoder::inject() {}

int16_t Encoder::getLeft() {
    const uint32_t primask = lockIrq();
    const int32_t count = leftPulseCount;
    leftPulseCount = 0;
    unlockIrq(primask);

    return clampToInt16(count * LEFT_ENCODER_SIGN);
}

int16_t Encoder::getRight() {
    const uint32_t primask = lockIrq();
    const int32_t count = rightPulseCount;
    rightPulseCount = 0;
    unlockIrq(primask);

    return clampToInt16(count * RIGHT_ENCODER_SIGN);
}

void Encoder::reset() {
    const uint32_t primask = lockIrq();
    leftPulseCount = 0;
    rightPulseCount = 0;
    unlockIrq(primask);
}

extern "C" void GROUP1_IRQHandler(void) {
    const uint32_t gpioAInterrupts = DL_GPIO_getEnabledInterruptStatus(GPIOA, 0xFFFFFFFFU);

    if ((gpioAInterrupts & Encoder_LeftA_PIN) != 0U) {
        if (DL_GPIO_readPins(Encoder_LeftB_PORT, Encoder_LeftB_PIN) != 0U) {
            ++leftPulseCount;
        } else {
            --leftPulseCount;
        }
    }

    if ((gpioAInterrupts & Encoder_RightA_PIN) != 0U) {
        if (DL_GPIO_readPins(Encoder_RightB_PORT, Encoder_RightB_PIN) != 0U) {
            ++rightPulseCount;
        } else {
            --rightPulseCount;
        }
    }

    if (gpioAInterrupts != 0U) {
        DL_GPIO_clearInterruptStatus(GPIOA, gpioAInterrupts);
    }

    const uint32_t gpioBInterrupts = DL_GPIO_getEnabledInterruptStatus(GPIOB, 0xFFFFFFFFU);
    if (gpioBInterrupts != 0U) {
        DL_GPIO_clearInterruptStatus(GPIOB, gpioBInterrupts);
    }
}