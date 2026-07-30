#include "Vision.h"

#include "ti_msp_dl_config.h"

#include <FreeRTOS.h>
#include <task.h>

#include <cstdint>
#include <cstring>

namespace {
constexpr uint8_t kFrameHead0 = 0xAAU;
constexpr uint8_t kFrameHead1 = 0x55U;
constexpr uint8_t kFrameTail = 0x00U;
constexpr uint8_t kFrameLength = 10U;
constexpr uint8_t kRxRingCapacity = 128U;
constexpr uint8_t kFrameQueueCapacity = 32U;

enum class ParsePhase : uint8_t {
    WaitHead0,
    WaitHead1,
    FillData
};

uint8_t rxRing[kRxRingCapacity]{};
volatile uint8_t rxRingHead = 0U;
volatile uint8_t rxRingTail = 0U;
volatile uint32_t rxOverflowCount = 0U;
volatile uint32_t rxByteCount = 0U;

ParsePhase parsePhase = ParsePhase::WaitHead0;
uint8_t rxFrame[kFrameLength]{};
uint8_t rxFrameIndex = 0U;
TickType_t lastFrameTick = 0U;
bool hasFrame = false;
VisionBallState ballState{};
VisionBallState frameQueue[kFrameQueueCapacity]{};
volatile uint8_t frameQueueHead = 0U;
volatile uint8_t frameQueueTail = 0U;

bool popReceivedByte(uint8_t *byte)
{
    if (byte == nullptr) {
        return false;
    }

    bool available = false;
    taskENTER_CRITICAL();
    if (rxRingTail != rxRingHead) {
        *byte = rxRing[rxRingTail];
        rxRingTail = static_cast<uint8_t>((rxRingTail + 1U) % kRxRingCapacity);
        available = true;
    }
    taskEXIT_CRITICAL();
    return available;
}

void resetParser()
{
    parsePhase = ParsePhase::WaitHead0;
    rxFrameIndex = 0U;
}

int16_t decodeS16Le(const uint8_t low, const uint8_t high)
{
    const uint16_t raw = static_cast<uint16_t>(low) |
                         (static_cast<uint16_t>(high) << 8U);
    return static_cast<int16_t>(raw);
}

void recordError(const VisionFrameError error)
{
    taskENTER_CRITICAL();
    ballState.lastError = error;
    ++ballState.errorCount;
    taskEXIT_CRITICAL();
}

void processCompleteFrame()
{
    if (rxFrame[9] != kFrameTail) {
        recordError(VisionFrameError::FrameTailMismatch);
        return;
    }

    const int16_t originRaw = decodeS16Le(rxFrame[2], rxFrame[3]);
    const int16_t ballRaw = decodeS16Le(rxFrame[4], rxFrame[5]);
    const int16_t velocityRaw = decodeS16Le(rxFrame[6], rxFrame[7]);
    const uint8_t flags = rxFrame[8];

    taskENTER_CRITICAL();
    ballState.ballXMm = static_cast<float>(ballRaw) / 10.0f;
    ballState.velocityMmPerS = static_cast<float>(velocityRaw) / 10.0f;
    ballState.originMm = static_cast<float>(originRaw) / 10.0f;
    ballState.flags = flags;
    ballState.detected = (flags & 0x01U) != 0U;
    ballState.stable = (flags & 0x02U) != 0U;
    ballState.lastError = VisionFrameError::None;
    ++ballState.frameCount;
    std::memcpy(ballState.lastRxFrame, rxFrame, kFrameLength);
    lastFrameTick = xTaskGetTickCount();
    hasFrame = true;

    const uint8_t nextQueueHead = static_cast<uint8_t>(
        (frameQueueHead + 1U) % kFrameQueueCapacity);
    if (nextQueueHead != frameQueueTail) {
        frameQueue[frameQueueHead] = ballState;
        frameQueueHead = nextQueueHead;
    } else {
        /* 队列满时只记录溢出，不修改当前帧的位置和速度。 */
        ++ballState.rxOverflowCount;
    }
    taskEXIT_CRITICAL();
}

void consumeByte(const uint8_t byte)
{
    switch (parsePhase) {
    case ParsePhase::WaitHead0:
        if (byte == kFrameHead0) {
            rxFrame[0] = byte;
            parsePhase = ParsePhase::WaitHead1;
        }
        break;

    case ParsePhase::WaitHead1:
        if (byte == kFrameHead1) {
            rxFrame[1] = byte;
            rxFrameIndex = 2U;
            parsePhase = ParsePhase::FillData;
        } else if (byte == kFrameHead0) {
            rxFrame[0] = byte;
        } else {
            recordError(VisionFrameError::FrameHeadMismatch);
            resetParser();
        }
        break;

    case ParsePhase::FillData:
        rxFrame[rxFrameIndex++] = byte;
        if (rxFrameIndex >= kFrameLength) {
            processCompleteFrame();
            resetParser();
        }
        break;
    }
}
} // namespace

extern "C" void HOST_INST_IRQHandler(void)
{
    uint8_t byte = 0U;
    while (DL_UART_receiveDataCheck(HOST_INST, &byte)) {
        ++rxByteCount;
        const uint8_t nextHead = static_cast<uint8_t>(
            (rxRingHead + 1U) % kRxRingCapacity);
        if (nextHead == rxRingTail) {
            ++rxOverflowCount;
            continue;
        }

        rxRing[rxRingHead] = byte;
        rxRingHead = nextHead;
    }
}

void Vision::init()
{
    taskENTER_CRITICAL();
    parsePhase = ParsePhase::WaitHead0;
    rxFrameIndex = 0U;
    rxRingHead = 0U;
    rxRingTail = 0U;
    rxOverflowCount = 0U;
    rxByteCount = 0U;
    frameQueueHead = 0U;
    frameQueueTail = 0U;
    lastFrameTick = 0U;
    hasFrame = false;
    ballState = {};
    ballState.lastError = VisionFrameError::None;
    taskEXIT_CRITICAL();

    uint8_t byte = 0U;
    while (DL_UART_receiveDataCheck(HOST_INST, &byte)) {
    }

    DL_UART_Main_clearInterruptStatus(HOST_INST, DL_UART_MAIN_INTERRUPT_RX);
    NVIC_ClearPendingIRQ(HOST_INST_INT_IRQN);
    DL_UART_Main_enableInterrupt(HOST_INST, DL_UART_MAIN_INTERRUPT_RX);
    NVIC_EnableIRQ(HOST_INST_INT_IRQN);
}

void Vision::inject()
{
    uint8_t byte = 0U;
    while (popReceivedByte(&byte)) {
        consumeByte(byte);
    }
}

VisionBallState Vision::getBallState()
{
    VisionBallState snapshot{};
    TickType_t frameTick = 0U;
    bool frameValid = false;

    taskENTER_CRITICAL();
    snapshot = ballState;
    snapshot.rxOverflowCount = rxOverflowCount;
    snapshot.rxByteCount = rxByteCount;
    frameTick = lastFrameTick;
    frameValid = hasFrame;
    taskEXIT_CRITICAL();

    if (frameValid) {
        const TickType_t ageTicks = xTaskGetTickCount() - frameTick;
        snapshot.lastFrameAgeMs = static_cast<uint32_t>(
            (static_cast<uint64_t>(ageTicks) * 1000ULL) /
            static_cast<uint64_t>(configTICK_RATE_HZ));
    } else {
        snapshot.lastFrameAgeMs = UINT32_MAX;
    }
    return snapshot;
}

bool Vision::pollBallState(VisionBallState *state)
{
    if (state == nullptr) {
        return false;
    }

    bool available = false;
    taskENTER_CRITICAL();
    if (frameQueueTail != frameQueueHead) {
        *state = frameQueue[frameQueueTail];
        frameQueueTail = static_cast<uint8_t>(
            (frameQueueTail + 1U) % kFrameQueueCapacity);
        available = true;
    }
    taskEXIT_CRITICAL();
    return available;
}

void Vision::resetCounters()
{
    taskENTER_CRITICAL();
    ballState.frameCount = 0U;
    ballState.errorCount = 0U;
    ballState.lastError = VisionFrameError::None;
    taskEXIT_CRITICAL();
}
