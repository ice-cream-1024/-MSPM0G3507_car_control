#include "../../include/user/Encoder.h"

namespace {
volatile int64_t leftPulseCount = 0;
volatile int64_t rightPulseCount = 0;
volatile int64_t leftTotalPulseCount = 0;
volatile int64_t rightTotalPulseCount = 0;

// PWM 正数前进时实测 L/R 都在减小，所以对外符号整体取反，让前进方向为正。
// 左轮原始顺时针为负向，右轮原始顺时针为正向；这里按小车前进方向统一修正。
constexpr int8_t LEFT_ENCODER_SIGN = -1;
constexpr int8_t RIGHT_ENCODER_SIGN = 1;

// 当前使用 GPIOA 中断计数：左右 A 相上升沿触发，读取 B 相判断方向。
constexpr bool ENCODER_USE_GPIO_INTERRUPT = true;
constexpr float SPEED_FILTER_ALPHA = 0.2f;
constexpr float RIGHT_REVERSE_SPEED_FILTER_ALPHA = 0.1f;

uint8_t lastLeftState = 0;
uint8_t lastRightState = 0;
bool leftSpeedFilterReady = false;
bool rightSpeedFilterReady = false;
float leftPulseFiltered = 0.0f;
float rightPulseFiltered = 0.0f;
int64_t rightReversePulseHistory[3] = {};
float rightReversePulseAverageHistory[3] = {};
uint8_t rightReversePulseHistorySize = 0;
uint8_t rightReversePulseHistoryIndex = 0;
int64_t chassisSpeedLastLeftTotal = 0;
int64_t chassisSpeedLastRightTotal = 0;
bool chassisSpeedReady = false;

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

uint8_t makeState(bool a, bool b) {
    return static_cast<uint8_t>((a ? 2U : 0U) | (b ? 1U : 0U));
}

uint8_t readLeftState() {
    return makeState(readLeftA(), readLeftB());
}

uint8_t readRightState() {
    return makeState(readRightA(), readRightB());
}

int8_t decodeStep(uint8_t previous, uint8_t current) {
    // 状态编码：00=0, 01=1, 10=2, 11=3。
    // +1 对应 00->01->11->10->00。
    // -1 对应 00->10->11->01->00。
    // 00->11、01->10 这类两个 bit 同时变化属于非法跳变，记 0，避免抖动造成乱计数。
    static constexpr int8_t table[16] = {
         0,  1, -1,  0,
        -1,  0,  0,  1,
         1,  0,  0, -1,
         0, -1,  1,  0,
    };

    return table[((previous & 0x03U) << 2U) | (current & 0x03U)];
}

int8_t decodeARisingStep(bool bLevel) {
    // SysConfig 当前只给左右 A 相配置了上升沿中断。
    // A 相上升沿到来时读取 B 相即可判断方向：B=1 为 +1，B=0 为 -1。
    return bLevel ? 1 : -1;
}

int64_t medianOfThree(const int64_t first, const int64_t second, const int64_t third) {
    if ((first <= second && second <= third) || (third <= second && second <= first)) {
        return second;
    }
    if ((second <= first && first <= third) || (third <= first && first <= second)) {
        return first;
    }
    return third;
}

float filterRightReversePulse(const int64_t pulse, const bool enabled) {
    if (!enabled) {
        rightReversePulseHistorySize = 0;
        rightReversePulseHistoryIndex = 0;
        return static_cast<float>(pulse);
    }

    const uint8_t writeIndex = rightReversePulseHistoryIndex;
    rightReversePulseHistory[writeIndex] = pulse;
    rightReversePulseHistoryIndex = static_cast<uint8_t>((writeIndex + 1U) % 3U);
    if (rightReversePulseHistorySize < 3U) {
        ++rightReversePulseHistorySize;
    }

    const int64_t medianPulse = rightReversePulseHistorySize < 3U
                                    ? pulse
                                    : medianOfThree(rightReversePulseHistory[0],
                                                    rightReversePulseHistory[1],
                                                    rightReversePulseHistory[2]);
    rightReversePulseAverageHistory[writeIndex] = static_cast<float>(medianPulse);

    float sum = 0.0f;
    for (uint8_t index = 0; index < rightReversePulseHistorySize; ++index) {
        sum += rightReversePulseAverageHistory[index];
    }
    return sum / static_cast<float>(rightReversePulseHistorySize);
}

void addLeftPulse(int64_t pulse) {
    leftPulseCount += pulse;
    leftTotalPulseCount += pulse;
}

void addRightPulse(int64_t pulse) {
    rightPulseCount += pulse;
    rightTotalPulseCount += pulse;
}
float calculateSpeedPps(const float pulse,
                        const uint32_t sampleMs,
                        const float alpha,
                        bool &filterReady,
                        float &pulseFiltered) {
    if (sampleMs == 0U) {
        return 0.0f;
    }

    const float pulseFloat = static_cast<float>(pulse);
    if (!filterReady) {
        pulseFiltered = pulseFloat;
        filterReady = true;
    } else {
        pulseFiltered = pulseFiltered * (1.0f - alpha) + pulseFloat * alpha;
    }

    const float sampleSeconds = static_cast<float>(sampleMs) / 1000.0f;
    return pulseFiltered / sampleSeconds;
}
} // namespace

void Encoder::init() {
    reset();
    resetTotal();

    lastLeftState = readLeftState();
    lastRightState = readRightState();

    if (ENCODER_USE_GPIO_INTERRUPT) {
        DL_GPIO_clearInterruptStatus(Encoder_LeftA_PORT, Encoder_LeftA_PIN | Encoder_RightA_PIN);
        DL_GPIO_enableInterrupt(Encoder_LeftA_PORT, Encoder_LeftA_PIN | Encoder_RightA_PIN);
        NVIC_EnableIRQ(GPIOA_INT_IRQn);
    }
}

void Encoder::inject() {}

void Encoder::poll() {
    const uint8_t leftState = readLeftState();
    const uint8_t rightState = readRightState();

    const int8_t leftStep = decodeStep(lastLeftState, leftState);
    const int8_t rightStep = decodeStep(lastRightState, rightState);

    if (leftStep != 0) {
        const uint32_t primask = lockIrq();
        addLeftPulse(leftStep);
        unlockIrq(primask);
    }

    if (rightStep != 0) {
        const uint32_t primask = lockIrq();
        addRightPulse(rightStep);
        unlockIrq(primask);
    }

    lastLeftState = leftState;
    lastRightState = rightState;
}

int64_t Encoder::getLeftPulse() {
    const uint32_t primask = lockIrq();
    const int64_t count = leftPulseCount;
    leftPulseCount = 0;
    unlockIrq(primask);

    return count * LEFT_ENCODER_SIGN;
}

int64_t Encoder::getRightPulse() {
    const uint32_t primask = lockIrq();
    const int64_t count = rightPulseCount;
    rightPulseCount = 0;
    unlockIrq(primask);

    return count * RIGHT_ENCODER_SIGN;
}

float Encoder::getLeft(const uint32_t sampleMs) {
    return calculateSpeedPps(getLeftPulse(), sampleMs, SPEED_FILTER_ALPHA,
                             leftSpeedFilterReady, leftPulseFiltered);
}

float Encoder::getRight(const uint32_t sampleMs) {
    return getRight(sampleMs, false);
}

float Encoder::getRight(const uint32_t sampleMs, const bool filterReverse) {
    const float pulse = filterRightReversePulse(getRightPulse(), filterReverse);
    const float alpha = filterReverse ? RIGHT_REVERSE_SPEED_FILTER_ALPHA : SPEED_FILTER_ALPHA;
    return calculateSpeedPps(pulse, sampleMs, alpha,
                             rightSpeedFilterReady, rightPulseFiltered);
}

float Encoder::getChassisSpeed(const uint32_t sampleMs) {
    if (sampleMs == 0U) {
        return 0.0f;
    }

    const uint32_t primask = lockIrq();
    const int64_t leftTotal = leftTotalPulseCount * LEFT_ENCODER_SIGN;
    const int64_t rightTotal = rightTotalPulseCount * RIGHT_ENCODER_SIGN;
    unlockIrq(primask);

    if (!chassisSpeedReady) {
        chassisSpeedLastLeftTotal = leftTotal;
        chassisSpeedLastRightTotal = rightTotal;
        chassisSpeedReady = true;
        return 0.0f;
    }

    const int64_t leftDelta = leftTotal - chassisSpeedLastLeftTotal;
    const int64_t rightDelta = rightTotal - chassisSpeedLastRightTotal;
    chassisSpeedLastLeftTotal = leftTotal;
    chassisSpeedLastRightTotal = rightTotal;

    const float sampleSeconds = static_cast<float>(sampleMs) / 1000.0f;
    const float averageDelta =
        static_cast<float>(leftDelta + rightDelta) * 0.5f;
    return averageDelta / sampleSeconds;
}

void Encoder::reset() {
    const uint32_t primask = lockIrq();
    leftPulseCount = 0;
    rightPulseCount = 0;
    leftSpeedFilterReady = false;
    rightSpeedFilterReady = false;
    leftPulseFiltered = 0.0f;
    rightPulseFiltered = 0.0f;
    rightReversePulseHistorySize = 0;
    rightReversePulseHistoryIndex = 0;
    chassisSpeedLastLeftTotal = leftTotalPulseCount * LEFT_ENCODER_SIGN;
    chassisSpeedLastRightTotal = rightTotalPulseCount * RIGHT_ENCODER_SIGN;
    chassisSpeedReady = false;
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
    chassisSpeedReady = false;
    unlockIrq(primask);
}

extern "C" void GROUP1_IRQHandler(void) {
    const uint32_t gpioAInterrupts = DL_GPIO_getEnabledInterruptStatus(GPIOA, 0xFFFFFFFFU);

    if (ENCODER_USE_GPIO_INTERRUPT) {
        if ((gpioAInterrupts & Encoder_LeftA_PIN) != 0U) {
            addLeftPulse(decodeARisingStep(readLeftB()));
        }
        if ((gpioAInterrupts & Encoder_RightA_PIN) != 0U) {
            addRightPulse(decodeARisingStep(readRightB()));
        }
    } else if (gpioAInterrupts != 0U) {
        Encoder::poll();
    }

    if (gpioAInterrupts != 0U) {
        DL_GPIO_clearInterruptStatus(GPIOA, gpioAInterrupts);
    }

    const uint32_t gpioBInterrupts = DL_GPIO_getEnabledInterruptStatus(GPIOB, 0xFFFFFFFFU);
    if (gpioBInterrupts != 0U) {
        DL_GPIO_clearInterruptStatus(GPIOB, gpioBInterrupts);
    }
}
