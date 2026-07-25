#include "../../include/user/Encoder.h"

namespace {
volatile int64_t leftPulseCount = 0;
volatile int64_t rightPulseCount = 0;
volatile int64_t leftTotalPulseCount = 0;
volatile int64_t rightTotalPulseCount = 0;

constexpr int8_t LEFT_ENCODER_SIGN = -1;
constexpr int8_t RIGHT_ENCODER_SIGN = 1;

// 测试阶段先用轮询 A 相边沿，避免 GPIO 中断配置问题影响硬件排查。
constexpr bool ENCODER_USE_GPIO_INTERRUPT = false;

bool lastLeftA = false;
bool lastRightA = false;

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

bool readLeftA() {
    return DL_GPIO_readPins(Encoder_LeftA_PORT, Encoder_LeftA_PIN) != 0U;
}

bool readLeftB() {
    return DL_GPIO_readPins(Encoder_LeftB_PORT, Encoder_LeftB_PIN) != 0U;
}

bool readRightA() {
    return DL_GPIO_readPins(Encoder_RightA_PORT, Encoder_RightA_PIN) != 0U;
}

bool readRightB() {
    return DL_GPIO_readPins(Encoder_RightB_PORT, Encoder_RightB_PIN) != 0U;
}

void addLeftPulse(int64_t pulse) {
    leftPulseCount += pulse;
    leftTotalPulseCount += pulse;
}

void addRightPulse(int64_t pulse) {
    rightPulseCount += pulse;
    rightTotalPulseCount += pulse;
}
} // namespace

void Encoder::init() {
    reset();
    resetTotal();

    lastLeftA = readLeftA();
    lastRightA = readRightA();

    if (ENCODER_USE_GPIO_INTERRUPT) {
        DL_GPIO_clearInterruptStatus(Encoder_LeftA_PORT, Encoder_LeftA_PIN | Encoder_RightA_PIN);
        DL_GPIO_enableInterrupt(Encoder_LeftA_PORT, Encoder_LeftA_PIN | Encoder_RightA_PIN);
        NVIC_EnableIRQ(GPIOA_INT_IRQn);
    }
}

void Encoder::inject() {}

void Encoder::poll() {
    const bool leftA = readLeftA();
    const bool rightA = readRightA();

    if (leftA != lastLeftA) {
        const int64_t pulse = readLeftB() ? 1 : -1;
        const uint32_t primask = lockIrq();
        addLeftPulse(pulse);
        unlockIrq(primask);
        lastLeftA = leftA;
    }

    if (rightA != lastRightA) {
        const int64_t pulse = readRightB() ? 1 : -1;
        const uint32_t primask = lockIrq();
        addRightPulse(pulse);
        unlockIrq(primask);
        lastRightA = rightA;
    }
}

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


uint8_t Encoder::leftALevel() {
    return readLeftA() ? 1U : 0U;
}

uint8_t Encoder::leftBLevel() {
    return readLeftB() ? 1U : 0U;
}

uint8_t Encoder::rightALevel() {
    return readRightA() ? 1U : 0U;
}

uint8_t Encoder::rightBLevel() {
    return readRightB() ? 1U : 0U;
}
void Encoder::resetTotal() {
    const uint32_t primask = lockIrq();
    leftTotalPulseCount = 0;
    rightTotalPulseCount = 0;
    unlockIrq(primask);
}

extern "C" void GROUP1_IRQHandler(void) {
    const uint32_t gpioAInterrupts = DL_GPIO_getEnabledInterruptStatus(GPIOA, 0xFFFFFFFFU);

    if (ENCODER_USE_GPIO_INTERRUPT) {
        if ((gpioAInterrupts & Encoder_LeftA_PIN) != 0U) {
            const int64_t pulse = readLeftB() ? 1 : -1;
            addLeftPulse(pulse);
        }

        if ((gpioAInterrupts & Encoder_RightA_PIN) != 0U) {
            const int64_t pulse = readRightB() ? 1 : -1;
            addRightPulse(pulse);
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

