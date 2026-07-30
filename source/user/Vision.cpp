#include "Vision.h"

#include "ti_msp_dl_config.h"

#include <FreeRTOS.h>
#include <task.h>

#include <cstring>

namespace {

/* 协议常量。 */
constexpr uint8_t kFrameHead1 = 0xAAU;
constexpr uint8_t kFrameHead2 = 0x55U;
constexpr uint8_t kFrameLength = 10U;

/* 解析状态机阶段。 */
enum class ParsePhase : uint8_t {
    WaitHead1,      // 等待 0xAA
    WaitHead2,      // 等待 0x55
    FillData,       // 填充剩余字节
};

/* RX 环形缓冲。 */
constexpr uint8_t kRxRingCapacity = 128U;

uint8_t rxRing[kRxRingCapacity]{};
volatile uint8_t rxRingHead = 0U;
volatile uint8_t rxRingTail = 0U;
volatile uint32_t rxOverflowCount = 0U;

/* 解析器状态。 */
ParsePhase parsePhase = ParsePhase::WaitHead1;
uint8_t rxFrame[kFrameLength]{};
uint8_t rxFrameIndex = 0U;

/* 最新成功解析的结果。 */
VisionBallState ballState{};

/* ---- RX 环形缓冲 ---- */

bool popReceivedByte(uint8_t *byte)
{
    if (byte == nullptr) {
        return false;
    }

    bool available = false;
    taskENTER_CRITICAL();
    if (rxRingTail != rxRingHead) {
        *byte = rxRing[rxRingTail];
        rxRingTail = static_cast<uint8_t>(
            (rxRingTail + 1U) % kRxRingCapacity);
        available = true;
    }
    taskEXIT_CRITICAL();
    return available;
}

/* ---- 帧解析 ---- */

void recordError(VisionFrameError error)
{
    ballState.lastError = error;
}

void processCompleteFrame()
{
    // s16 LE 解码
    const int16_t originRaw = static_cast<int16_t>(
        (static_cast<uint16_t>(rxFrame[3]) << 8U) |
         static_cast<uint16_t>(rxFrame[2]));
    const int16_t ballRaw = static_cast<int16_t>(
        (static_cast<uint16_t>(rxFrame[5]) << 8U) |
         static_cast<uint16_t>(rxFrame[4]));
    const int16_t velRaw = static_cast<int16_t>(
        (static_cast<uint16_t>(rxFrame[7]) << 8U) |
         static_cast<uint16_t>(rxFrame[6]));
    const uint8_t flags = rxFrame[8];

    // 物理量还原：0.1mm → mm, 0.1mm/s → mm/s
    const float ball_x_mm = static_cast<float>(ballRaw)   / 10.0f;
    const float vel_mm_s  = static_cast<float>(velRaw)    / 10.0f;
    const float origin_mm = static_cast<float>(originRaw) / 10.0f;

    taskENTER_CRITICAL();
    ballState.ball_x_mm  = ball_x_mm;
    ballState.vel_mm_s   = vel_mm_s;
    ballState.origin_mm  = origin_mm;
    ballState.flags      = flags;
    ballState.detected   = (flags & 0x01U) != 0U;
    ballState.stable     = (flags & 0x02U) != 0U;
    ballState.lastError  = VisionFrameError::None;
    ballState.frameCount = ballState.frameCount + 1U;
    std::memcpy(ballState.lastRxFrame, rxFrame, kFrameLength);
    taskEXIT_CRITICAL();
}

void consumeByte(const uint8_t byte)
{
    switch (parsePhase) {
    case ParsePhase::WaitHead1: {
        if (byte == kFrameHead1) {
            parsePhase = ParsePhase::WaitHead2;
        }
        // 非 0xAA 静默丢弃。
        break;
    }

    case ParsePhase::WaitHead2: {
        if (byte == kFrameHead2) {
            parsePhase   = ParsePhase::FillData;
            rxFrameIndex = 2U;
            rxFrame[0]   = kFrameHead1;
            rxFrame[1]   = kFrameHead2;
        } else {
            // 不是 0x55，复位重新寻找帧头。
            recordError(VisionFrameError::FrameHeadMismatch);
            parsePhase = ParsePhase::WaitHead1;
        }
        break;
    }

    case ParsePhase::FillData: {
        rxFrame[rxFrameIndex++] = byte;
        if (rxFrameIndex >= kFrameLength) {
            processCompleteFrame();
            parsePhase = ParsePhase::WaitHead1;
        }
        break;
    }
    }
}

} // namespace

/* ---- UART3 ISR ---- */

extern "C" void UART3_IRQHandler(void)
{
    uint8_t byte = 0U;
    while (DL_UART_receiveDataCheck(HOST_INST, &byte)) {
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

/* ---- Vision 类 ---- */

void Vision::init()
{
    parsePhase      = ParsePhase::WaitHead1;
    rxFrameIndex    = 0U;
    rxRingHead      = 0U;
    rxRingTail      = 0U;
    rxOverflowCount = 0U;

    ballState = {};
    ballState.lastError = VisionFrameError::None;

    // 清理 UART3 RX FIFO 残留
    uint8_t byte = 0U;
    while (DL_UART_receiveDataCheck(HOST_INST, &byte)) {
    }

    // 启用 UART3 RX 中断
    DL_UART_Main_clearInterruptStatus(
        HOST_INST, DL_UART_MAIN_INTERRUPT_RX);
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
    taskENTER_CRITICAL();
    snapshot = ballState;
    taskEXIT_CRITICAL();
    return snapshot;
}

void Vision::resetCounters()
{
    taskENTER_CRITICAL();
    ballState.frameCount = 0U;
    ballState.lastError  = VisionFrameError::None;
    taskEXIT_CRITICAL();
}
