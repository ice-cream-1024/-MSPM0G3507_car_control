#include "ZdtStepper.h"

#include "TuningConfig.h"
#include "ti_msp_dl_config.h"

#include <FreeRTOS.h>
#include <semphr.h>
#include <task.h>

#include <cmath>
#include <cstdint>
#include <limits>

namespace {
constexpr uint8_t kCheckByte = 0x6BU;
constexpr uint8_t kCommandEnable = 0xF3U;
constexpr uint8_t kCommandResetPosition = 0x0AU;
constexpr uint8_t kCommandFastConfig = 0xF1U;
// Emm V2快速位置模式：F1配置参数，FC发送本次相对脉冲数。
constexpr uint8_t kCommandFastPosition = 0xFCU;
constexpr uint8_t kCommandReadPosition = 0x36U;
constexpr uint8_t kCommandStop = 0xFEU;
constexpr uint8_t kCommandOk = 0x02U;
constexpr uint8_t kCommandDone = 0x9FU;
constexpr uint8_t kCommandParameterError = 0xE2U;
constexpr uint8_t kCommandFrameError = 0xEEU;
constexpr uint8_t kCommandStopAuxiliary = 0x98U;
constexpr uint8_t kCommandResetAuxiliary = 0x6DU;
constexpr uint8_t kCommandEnableAuxiliary = 0xABU;

constexpr uint32_t kPulsesPerRevolution =
    static_cast<uint32_t>(ZDT_STEPPER_FULL_STEPS) *
    static_cast<uint32_t>(ZDT_STEPPER_MICROSTEP);
constexpr float kEncoderCountsPerRevolution = 65536.0f;
constexpr TickType_t kResponseTimeoutTicks = pdMS_TO_TICKS(500U);

enum class StartupPhase : uint8_t {
    SendEnable,
    WaitEnable,
    SendFastConfig,
    WaitFastConfig,
    VerifyLink,
    Ready,
    Fault
};

ZdtStepperState state{};
StartupPhase startupPhase = StartupPhase::SendEnable;
bool fastConfigRejected = false;
bool targetPending = false;
int32_t targetPulse = 0;
int32_t sentTargetPulse = 0;
ZdtStepperMotionMode motionModeRequested = ZdtStepperMotionMode::Normal;
ZdtStepperMotionMode motionModeApplied = ZdtStepperMotionMode::Normal;
bool motionProfilePending = false;
ZdtStepperMotionMode motionProfileRequested = ZdtStepperMotionMode::Normal;
TickType_t motionProfileDeadline = 0U;
uint32_t lastResponseTick = 0U;
uint32_t lastPositionRequestTick = 0U;
TickType_t startupDeadline = 0U;

uint8_t rxFrame[8]{};
uint8_t rxLength = 0U;
uint8_t rxExpectedLength = 0U;
StaticSemaphore_t uartMutexStorage{};
SemaphoreHandle_t uartMutex = nullptr;

constexpr TickType_t kUartLockTimeoutTicks = pdMS_TO_TICKS(10U);
constexpr uint8_t kRxRingCapacity = 64U;

uint8_t rxRing[kRxRingCapacity]{};
volatile uint8_t rxRingHead = 0U;
volatile uint8_t rxRingTail = 0U;
volatile uint32_t rxOverflowCount = 0U;

void clearFrameParser()
{
    rxLength = 0U;
    rxExpectedLength = 0U;
}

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

bool sendFrame(const uint8_t *frame, const uint8_t length)
{
    if (frame == nullptr || length == 0U) {
        return false;
    }

    taskENTER_CRITICAL();
    state.lastTxLength = length > sizeof(state.lastTxFrame)
                             ? sizeof(state.lastTxFrame)
                             : length;
    for (uint8_t i = 0U; i < state.lastTxLength; ++i) {
        state.lastTxFrame[i] = frame[i];
    }
    taskEXIT_CRITICAL();

    if (uartMutex != nullptr &&
        xSemaphoreTake(uartMutex, kUartLockTimeoutTicks) != pdTRUE) {
        return false;
    }

    for (uint8_t i = 0U; i < length; ++i) {
        DL_UART_transmitDataBlocking(ZDT_MOTOR_INST, frame[i]);
    }

    if (uartMutex != nullptr) {
        xSemaphoreGive(uartMutex);
    }
    return true;
}

bool sendFastConfigFrame(const uint16_t speedRpm,
                         const uint8_t acceleration)
{
    const uint8_t frame[8] = {
        ZDT_STEPPER_ADDRESS,
        kCommandFastConfig,
        static_cast<uint8_t>((speedRpm >> 8U) & 0xFFU),
        static_cast<uint8_t>(speedRpm & 0xFFU),
        acceleration,
        // F1运动模式：00为相对位置模式，FC随后发送增量脉冲。
        0x00U,
        0x00U,
        kCheckByte
    };
    return sendFrame(frame, sizeof(frame));
}

bool angleToPulse(const float angleDeg, int32_t *pulseOut)
{
    if (pulseOut == nullptr) {
        return false;
    }

    const float motorAngleDeg =
        angleDeg * ZDT_BEAM_TRANSMISSION_RATIO * ZDT_BEAM_DIRECTION_SIGN +
        ZDT_BEAM_ZERO_OFFSET_DEG;
    const float pulse = motorAngleDeg *
                        static_cast<float>(kPulsesPerRevolution) / 360.0f;

    if (!std::isfinite(pulse) ||
        pulse > static_cast<float>(std::numeric_limits<int32_t>::max()) ||
        pulse < static_cast<float>(std::numeric_limits<int32_t>::min())) {
        return false;
    }

    *pulseOut = static_cast<int32_t>(
        pulse >= 0.0f ? pulse + 0.5f : pulse - 0.5f);
    return true;
}

void sendLatestTarget()
{
    if (!targetPending || !state.configured || !state.enabled ||
        motionProfilePending || motionModeRequested != motionModeApplied) {
        return;
    }

    const int64_t delta = static_cast<int64_t>(targetPulse) -
                          static_cast<int64_t>(sentTargetPulse);
    if (delta == 0) {
        targetPending = false;
        return;
    }
    if (delta > std::numeric_limits<int32_t>::max() ||
        delta < std::numeric_limits<int32_t>::min()) {
        state.lastError = ZdtStepperError::ParameterError;
        return;
    }

    const uint32_t rawPulse = static_cast<uint32_t>(
        static_cast<int32_t>(delta));
    const uint8_t frame[7] = {
        ZDT_STEPPER_ADDRESS,
        kCommandFastPosition,
        static_cast<uint8_t>((rawPulse >> 24U) & 0xFFU),
        static_cast<uint8_t>((rawPulse >> 16U) & 0xFFU),
        static_cast<uint8_t>((rawPulse >> 8U) & 0xFFU),
        static_cast<uint8_t>(rawPulse & 0xFFU),
        kCheckByte
    };

    if (sendFrame(frame, sizeof(frame))) {
        taskENTER_CRITICAL();
        state.lastPositionTxLength = sizeof(frame);
        for (uint8_t i = 0U; i < state.lastPositionTxLength; ++i) {
            state.lastPositionTxFrame[i] = frame[i];
        }
        taskEXIT_CRITICAL();
        sentTargetPulse = static_cast<int32_t>(
            static_cast<int64_t>(sentTargetPulse) + delta);
        targetPending = false;
    }
}

void applyResponseCode(const uint8_t response)
{
    lastResponseTick = static_cast<uint32_t>(xTaskGetTickCount());
    state.online = true;

    if (response == kCommandOk || response == kCommandDone) {
        state.lastError = ZdtStepperError::None;
    } else if (response == kCommandParameterError) {
        state.lastError = ZdtStepperError::ParameterError;
    } else if (response == kCommandFrameError) {
        state.lastError = ZdtStepperError::FrameError;
    } else {
        state.lastError = ZdtStepperError::FrameError;
    }
}

void processFrame()
{
    taskENTER_CRITICAL();
    state.lastRxLength = rxLength > sizeof(state.lastRxFrame)
                             ? sizeof(state.lastRxFrame)
                             : rxLength;
    for (uint8_t i = 0U; i < state.lastRxLength; ++i) {
        state.lastRxFrame[i] = rxFrame[i];
    }
    taskEXIT_CRITICAL();

    if (rxLength < 4U || rxFrame[0] != ZDT_STEPPER_ADDRESS ||
        rxFrame[rxLength - 1U] != kCheckByte) {
        taskENTER_CRITICAL();
        ++state.frameErrorCount;
        state.lastError = ZdtStepperError::FrameError;
        taskEXIT_CRITICAL();
        clearFrameParser();
        return;
    }

    const uint8_t command = rxFrame[1];
    if (command == kCommandReadPosition && rxLength == 8U) {
        const uint32_t rawPosition =
            (static_cast<uint32_t>(rxFrame[3]) << 24U) |
            (static_cast<uint32_t>(rxFrame[4]) << 16U) |
            (static_cast<uint32_t>(rxFrame[5]) << 8U) |
            static_cast<uint32_t>(rxFrame[6]);
        // 0x36返回的是编码器角度计数，厂家例程按65536计数对应一圈换算。
        float positionDeg = static_cast<float>(rawPosition) * 360.0f /
                            kEncoderCountsPerRevolution;
        if (rxFrame[2] != 0U) {
            positionDeg = -positionDeg;
        }
        state.actualAngleDeg = positionDeg;
        applyResponseCode(kCommandOk);
        if (startupPhase == StartupPhase::VerifyLink) {
            state.configured = true;
            state.lastError = ZdtStepperError::None;
            startupPhase = StartupPhase::Ready;
        }
    } else if (rxLength == 4U) {
        applyResponseCode(rxFrame[2]);

        if (command == kCommandEnable && rxFrame[2] == kCommandOk) {
            state.enabled = true;
        }
        if (command == kCommandFastConfig) {
            if (motionProfilePending) {
                motionProfilePending = false;
                if (rxFrame[2] == kCommandOk) {
                    motionModeApplied = motionProfileRequested;
                    state.configured = true;
                    state.lastError = ZdtStepperError::None;
                } else {
                    state.configured = false;
                }
            } else if (startupPhase == StartupPhase::WaitFastConfig) {
                if (rxFrame[2] == kCommandOk) {
                    state.configured = true;
                    motionModeApplied = ZdtStepperMotionMode::Normal;
                    startupPhase = StartupPhase::Ready;
                } else {
                    state.configured = false;
                    fastConfigRejected = true;
                    startupPhase = StartupPhase::Fault;
                }
            }
        }
        if (command == kCommandFastPosition) {
            state.lastPositionResponse = rxFrame[2];
        }
    } else {
        taskENTER_CRITICAL();
        ++state.frameErrorCount;
        state.lastError = ZdtStepperError::FrameError;
        taskEXIT_CRITICAL();
    }

    clearFrameParser();
}

void consumeByte(const uint8_t byte)
{
    if (rxLength == 0U) {
        if (byte != ZDT_STEPPER_ADDRESS) {
            return;
        }
        rxFrame[rxLength++] = byte;
        return;
    }

    if (rxLength >= sizeof(rxFrame)) {
        clearFrameParser();
        return;
    }

    rxFrame[rxLength++] = byte;
    if (rxLength == 2U) {
        rxExpectedLength = rxFrame[1] == kCommandReadPosition ? 8U : 4U;
    }

    if (rxExpectedLength != 0U && rxLength == rxExpectedLength) {
        processFrame();
    }
}

void sendStartupCommand()
{
    const TickType_t now = xTaskGetTickCount();

    if (startupPhase == StartupPhase::SendEnable) {
        const uint8_t frame[6] = {
            ZDT_STEPPER_ADDRESS,
            kCommandEnable,
            kCommandEnableAuxiliary,
            0x01U,
            0x00U,
            kCheckByte
        };
        sendFrame(frame, sizeof(frame));
        startupPhase = StartupPhase::WaitEnable;
        startupDeadline = now + pdMS_TO_TICKS(100U);
        return;
    }

    if (startupPhase == StartupPhase::WaitEnable) {
        if (state.enabled) {
            startupPhase = StartupPhase::SendFastConfig;
        } else if (now >= startupDeadline) {
            // X42S上电后可能尚未完成初始化，未收到F3确认时重新发送使能帧。
            startupPhase = StartupPhase::SendEnable;
        }
        return;
    }

    if (startupPhase == StartupPhase::SendFastConfig) {
        sendFastConfigFrame(ZDT_STEPPER_SPEED_RPM,
                            ZDT_STEPPER_ACCELERATION);
        startupPhase = StartupPhase::WaitFastConfig;
        startupDeadline = now + pdMS_TO_TICKS(100U);
        return;
    }

    if (startupPhase == StartupPhase::WaitFastConfig) {
        if (state.configured) {
            startupPhase = StartupPhase::Ready;
        } else if (fastConfigRejected) {
            startupPhase = StartupPhase::Fault;
        } else if (now >= startupDeadline) {
            // Response=None 时控制命令不返回 ACK；改用实际位置读取确认串口仍在线。
            const uint8_t frame[3] = {
                ZDT_STEPPER_ADDRESS,
                kCommandReadPosition,
                kCheckByte
            };
            sendFrame(frame, sizeof(frame));
            startupPhase = StartupPhase::VerifyLink;
            startupDeadline = now + pdMS_TO_TICKS(100U);
        }
        return;
    }

    if (startupPhase == StartupPhase::VerifyLink && now >= startupDeadline) {
        state.configured = false;
        state.enabled = false;
        state.lastError = ZdtStepperError::Timeout;
        startupPhase = StartupPhase::SendEnable;
        fastConfigRejected = false;
        return;
    }

    if (startupPhase == StartupPhase::Fault) {
        // 显式收到参数/保护错误时停止自动重试，避免持续发送运动相关配置。
        return;
    }
}

void processMotionProfile()
{
    if (startupPhase != StartupPhase::Ready) {
        return;
    }

    const TickType_t now = xTaskGetTickCount();
    if (motionProfilePending) {
        if (now >= motionProfileDeadline) {
            motionProfilePending = false;
            state.configured = false;
            state.lastError = ZdtStepperError::Timeout;
        }
        return;
    }

    if (motionModeRequested == motionModeApplied) {
        return;
    }

    uint16_t speedRpm = static_cast<uint16_t>(ZDT_STEPPER_SPEED_RPM);
    uint8_t acceleration = static_cast<uint8_t>(ZDT_STEPPER_ACCELERATION);
    if (motionModeRequested == ZdtStepperMotionMode::Brake) {
        speedRpm = static_cast<uint16_t>(ZDT_STEPPER_BRAKE_SPEED_RPM);
        acceleration = static_cast<uint8_t>(ZDT_STEPPER_BRAKE_ACCELERATION);
    } else if (motionModeRequested == ZdtStepperMotionMode::Return) {
        speedRpm = static_cast<uint16_t>(ZDT_STEPPER_RETURN_SPEED_RPM);
        acceleration = static_cast<uint8_t>(ZDT_STEPPER_RETURN_ACCELERATION);
    }

    if (sendFastConfigFrame(speedRpm, acceleration)) {
        motionProfileRequested = motionModeRequested;
        motionProfilePending = true;
        motionProfileDeadline = now + pdMS_TO_TICKS(100U);
    }
}
} // namespace

extern "C" void UART2_IRQHandler(void)
{
    uint8_t byte = 0U;
    while (DL_UART_receiveDataCheck(ZDT_MOTOR_INST, &byte)) {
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

void ZdtStepper::init()
{
    state = {};
    state.lastError = ZdtStepperError::NotConfigured;
    state.lastPositionResponse = 0xFFU;
    startupPhase = StartupPhase::SendEnable;
    fastConfigRejected = false;
    targetPending = false;
    targetPulse = 0;
    sentTargetPulse = 0;
    motionModeRequested = ZdtStepperMotionMode::Normal;
    motionModeApplied = ZdtStepperMotionMode::Normal;
    motionProfilePending = false;
    motionProfileRequested = ZdtStepperMotionMode::Normal;
    motionProfileDeadline = 0U;
    lastResponseTick = 0U;
    lastPositionRequestTick = 0U;
    clearFrameParser();
    rxRingHead = 0U;
    rxRingTail = 0U;
    rxOverflowCount = 0U;

    if (uartMutex == nullptr) {
        uartMutex = xSemaphoreCreateMutexStatic(&uartMutexStorage);
    }

    uint8_t byte = 0U;
    while (DL_UART_receiveDataCheck(ZDT_MOTOR_INST, &byte)) {
        // 清理 SysConfig 初始化后 UART2 FIFO 中可能残留的字节。
    }

    DL_UART_Main_clearInterruptStatus(
        ZDT_MOTOR_INST, DL_UART_MAIN_INTERRUPT_RX);
    NVIC_ClearPendingIRQ(ZDT_MOTOR_INST_INT_IRQN);
    DL_UART_Main_enableInterrupt(ZDT_MOTOR_INST, DL_UART_MAIN_INTERRUPT_RX);
    NVIC_EnableIRQ(ZDT_MOTOR_INST_INT_IRQN);
}

void ZdtStepper::inject()
{
    uint8_t byte = 0U;
    while (popReceivedByte(&byte)) {
        consumeByte(byte);
    }

    if (startupPhase != StartupPhase::Ready) {
        sendStartupCommand();
    }

    processMotionProfile();
    sendLatestTarget();

    const TickType_t now = xTaskGetTickCount();
    if (state.configured &&
        (now - static_cast<TickType_t>(lastPositionRequestTick)) >= pdMS_TO_TICKS(100U)) {
        requestActualAngle();
        lastPositionRequestTick = static_cast<uint32_t>(now);
    }

    if (state.online &&
        (now - static_cast<TickType_t>(lastResponseTick)) > kResponseTimeoutTicks) {
        state.online = false;
        state.lastError = ZdtStepperError::Timeout;
    }
}

bool ZdtStepper::enable(const bool enabled)
{
    const uint8_t frame[6] = {
        ZDT_STEPPER_ADDRESS,
        kCommandEnable,
        kCommandEnableAuxiliary,
        enabled ? 0x01U : 0x00U,
        0x00U,
        kCheckByte
    };
    const bool sent = sendFrame(frame, sizeof(frame));
    if (sent) {
        if (!enabled) {
            taskENTER_CRITICAL();
            targetPending = false;
            taskEXIT_CRITICAL();
        }
        state.enabled = enabled;
    }
    return sent;
}

bool ZdtStepper::setCurrentPositionZero()
{
    const uint8_t frame[4] = {
        ZDT_STEPPER_ADDRESS,
        kCommandResetPosition,
        kCommandResetAuxiliary,
        kCheckByte
    };
    const bool sent = sendFrame(frame, sizeof(frame));
    if (sent) {
        // 电机坐标清零后，同步软件的绝对目标和相对脉冲基准。
        taskENTER_CRITICAL();
        state.targetAngleDeg = 0.0f;
        targetPulse = 0;
        sentTargetPulse = 0;
        targetPending = false;
        state.lastPositionTxLength = 0U;
        state.lastPositionResponse = 0xFFU;
        taskEXIT_CRITICAL();
    }
    return sent;
}

bool ZdtStepper::configureFastPosition(const uint16_t speedRpm,
                                       const uint8_t acceleration)
{
    const uint8_t frame[8] = {
        ZDT_STEPPER_ADDRESS,
        kCommandFastConfig,
        static_cast<uint8_t>((speedRpm >> 8U) & 0xFFU),
        static_cast<uint8_t>(speedRpm & 0xFFU),
        acceleration,
        // F1运动模式：00为相对位置模式，FC随后发送增量脉冲。
        0x00U,
        0x00U,
        kCheckByte
    };
    const bool sent = sendFrame(frame, sizeof(frame));
    if (sent) {
        taskENTER_CRITICAL();
        startupPhase = StartupPhase::WaitFastConfig;
        startupDeadline = xTaskGetTickCount() + pdMS_TO_TICKS(100U);
        fastConfigRejected = false;
        state.configured = false;
        state.lastError = ZdtStepperError::NotConfigured;
        taskEXIT_CRITICAL();
    }
    return sent;
}

bool ZdtStepper::setAngle(const float angleDeg)
{
    if (!std::isfinite(angleDeg)) {
        state.lastError = ZdtStepperError::ParameterError;
        return false;
    }

    int32_t pulse = 0;
    if (!angleToPulse(angleDeg, &pulse)) {
        state.lastError = ZdtStepperError::ParameterError;
        return false;
    }

    taskENTER_CRITICAL();
    state.targetAngleDeg = angleDeg;
    targetPulse = pulse;
    targetPending = true;
    taskEXIT_CRITICAL();
    return true;
}

bool ZdtStepper::setMotionMode(const ZdtStepperMotionMode mode)
{
    taskENTER_CRITICAL();
    motionModeRequested = mode;
    taskEXIT_CRITICAL();
    return true;
}

bool ZdtStepper::requestActualAngle()
{
    const uint8_t frame[3] = {
        ZDT_STEPPER_ADDRESS,
        kCommandReadPosition,
        kCheckByte
    };
    return sendFrame(frame, sizeof(frame));
}

bool ZdtStepper::stop()
{
    const uint8_t frame[5] = {
        ZDT_STEPPER_ADDRESS,
        kCommandStop,
        kCommandStopAuxiliary,
        0x00U,
        kCheckByte
    };
    taskENTER_CRITICAL();
    targetPending = false;
    taskEXIT_CRITICAL();

    const bool sent = sendFrame(frame, sizeof(frame));
    return sent;
}

ZdtStepperState ZdtStepper::getState()
{
    ZdtStepperState snapshot{};
    taskENTER_CRITICAL();
    snapshot = state;
    snapshot.rxOverflowCount = rxOverflowCount;
    taskEXIT_CRITICAL();
    return snapshot;
}
