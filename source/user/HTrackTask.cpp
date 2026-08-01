#include "../../include/user/HTrackTask.h"

#include "../../include/user/Encoder.h"
#include "../../include/user/Motor.h"
#include "../../include/user/MotorControl.h"
#include "../../include/user/Pid.h"
#include "../../include/user/Tracker.h"
#include "../../include/user/TuningConfig.h"

#include <cmath>

namespace {
enum class RunMode : uint8_t {
    None,
    Measure,
    SingleCar,
    WithBall,
};

enum class RunState : uint8_t {
    Idle,
    WaitStart,
    Running,
    Aligning,
    Stopped,
    Error,
};

enum class AlignmentPhase : uint8_t {
    None,
    FirstDirection,
    OppositeDirection,
    ReturnToMarker,
};

enum class AlignmentTrigger : uint8_t {
    Marker,
    Encoder,
    NoMarker,
};

RunMode currentMode = RunMode::None;
RunState currentState = RunState::Idle;
uint8_t requestedLapCount = 0U;
uint8_t completedLapCount = 0U;
bool markerLatched = false;
int64_t measuredLeftPulseSum = 0;
int64_t measuredRightPulseSum = 0;
int64_t lapLeftDistance = 0;
int64_t lapRightDistance = 0;
int64_t startLeftTotal = 0;
int64_t startRightTotal = 0;
bool lapTargetsReady = false;
int64_t ballLeftDistance = 0;
int64_t ballRightDistance = 0;
bool ballTargetsReady = false;
float ballCommandedSpeed = 0.0f;
float ballSpeedSign = 1.0f;
float singleCarCommandedSpeed = 0.0f;
int8_t alignmentFirstDirection = 1;
int8_t alignmentReturnDirection = 1;
int64_t alignmentPhaseStartLeft = 0;
int64_t alignmentPhaseStartRight = 0;
int64_t alignmentMarkerLeft = 0;
int64_t alignmentMarkerRight = 0;
AlignmentPhase alignmentPhase = AlignmentPhase::None;
AlignmentTrigger alignmentTrigger = AlignmentTrigger::Marker;
uint32_t alignmentSettleCycles = 0U;
bool alignmentWaitForMarkerClear = false;

int64_t absInt64(const int64_t value) {
    return value < 0 ? -value : value;
}

int64_t maxInt64(const int64_t left, const int64_t right) {
    return left > right ? left : right;
}

float maxFloat(const float left, const float right) {
    return left > right ? left : right;
}

float minFloat(const float left, const float right) {
    return left < right ? left : right;
}

void resetMarkerDetector() {
    markerLatched = false;
}

bool isContiguousStopPattern(const uint8_t raw) {
    // 连续的三路及以上黑线组合，例如123、3456、678。
    // 不允许两个分离区域同时为黑，例如1238、15678。
    for (uint8_t start = 0U; start < TRACKER_SENSOR_COUNT; ++start) {
        uint8_t pattern = 0U;
        for (uint8_t end = start; end < TRACKER_SENSOR_COUNT; ++end) {
            pattern |= static_cast<uint8_t>(1U << end);
            const uint8_t length = static_cast<uint8_t>(end - start + 1U);
            if (length >= 3U && raw == pattern) {
                return true;
            }
        }
    }

    return false;
}

bool isAllowedStopPattern(const uint8_t raw) {
    // 前进过程排除567、345678和45678；回线过程仍使用完整的连续黑线识别逻辑。
    if (raw == 0x70U || raw == 0xFCU || raw == 0xF8U) {
        return false;
    }

    return isContiguousStopPattern(raw);
}

// 用户指定的停车 pattern（readRaw 值，bit0 在最左，与蓝牙 [track] 显示一致）。
// 超过 99% 后识别到其中任意一种即触发停车。
bool isStopPattern(const uint8_t raw) {
    switch (raw) {
        case 0xF8U: case 0xF0U: case 0xE0U: case 0xC0U: case 0x80U: case 0x00U:
        case 0xF1U: case 0xE1U: case 0xC1U: case 0x81U: case 0x01U:
        case 0xE3U: case 0xC3U: case 0x83U: case 0x03U:
        case 0xC7U: case 0x87U: case 0x07U:
        case 0x8FU: case 0x0FU:
            return true;
        default:
            return false;
    }
}

bool markerEvent(const bool includeReturnOnlyPatterns,
                 const uint8_t markerPhase) {
    const uint8_t raw = Tracker::readBlackRaw();
    const bool markerPresent = isStopPattern(raw);

    if (!markerPresent) {
        markerLatched = false;
        return false;
    }

    if (!markerLatched) {
        markerLatched = true;
        Tuning::hTrackMarkerRaw = raw;
        Tuning::hTrackMarkerPhase = markerPhase;
        Tuning::hTrackMarkerReason =
            alignmentTrigger == AlignmentTrigger::Encoder
                ? 1U
                : alignmentTrigger == AlignmentTrigger::NoMarker ? 2U : 0U;
        Tuning::hTrackMarkerEvent = true;
        return true;
    }

    return false;
}

bool markerStopEvent() {
    return markerEvent(false, 0U);
}

bool returnMarkerEvent(const uint8_t markerPhase) {
    return markerEvent(true, markerPhase);
}

bool consumeRequest(volatile bool &request) {
    if (!request) {
        return false;
    }

    request = false;
    return true;
}

bool applyTrackPid(const uint8_t trackPidId) {
    switch (trackPidId) {
        case 1U:
            PID_Set(&TurnErrorPid,
                    Tuning::hTrackPid1Kp,
                    H_TRACK_PID_1_KI,
                    H_TRACK_PID_1_KD);
            return true;
        case 2U:
            PID_Set(&TurnErrorPid,
                    H_TRACK_PID_2_KP,
                    H_TRACK_PID_2_KI,
                    H_TRACK_PID_2_KD);
            return true;
        case 3U:
            PID_Set(&TurnErrorPid,
                    Tuning::hTrackPid3Kp,
                    H_TRACK_PID_3_KI,
                    H_TRACK_PID_3_KD);
            return true;
        default:
            return false;
    }
}

void enterMode(const RunMode mode, const uint8_t trackPidId) {
    if (currentMode == mode) {
        return;
    }

    currentMode = mode;
    currentState = RunState::WaitStart;
    resetMarkerDetector();

    if (!applyTrackPid(trackPidId)) {
        currentState = RunState::Error;
    }
}

void finishByEmergencyStop() {
    Motor::emergencyStop();
    currentState = RunState::Stopped;
}

void startFromMarker() {
    Tracker::reset();
    // 保存启动瞬间的累计值，运行距离始终使用“当前值 - 启动值”。
    // 这样不要求系统上电时编码器累计值为零，也不会破坏全局累计计数。
    startLeftTotal = Encoder::getLeftTotal();
    startRightTotal = Encoder::getRightTotal();
    if (currentMode == RunMode::SingleCar) {
        singleCarCommandedSpeed = 0.0f;
        alignmentPhase = AlignmentPhase::None;
    }
    currentState = RunState::Running;
}

int8_t signOfSpeed(const float speed) {
    return speed < 0.0f ? -1 : 1;
}

void startAlignment(const float baseSpeed,
                    const bool markerTriggered,
                    const int64_t markerLeft,
                    const int64_t markerRight,
                    const AlignmentTrigger trigger) {
    Motor::emergencyStop();
    currentState = RunState::Aligning;
    alignmentPhase = AlignmentPhase::FirstDirection;
    alignmentFirstDirection = signOfSpeed(baseSpeed);
    alignmentPhaseStartLeft = Encoder::getLeftTotal();
    alignmentPhaseStartRight = Encoder::getRightTotal();
    alignmentMarkerLeft = markerLeft;
    alignmentMarkerRight = markerRight;
    alignmentTrigger = trigger;
    alignmentSettleCycles =
        (H_TRACK_SINGLE_MARKER_SETTLE_TIME_MS +
         H_TRACK_SINGLE_CONTROL_PERIOD_MS - 1U) /
        H_TRACK_SINGLE_CONTROL_PERIOD_MS;
    alignmentWaitForMarkerClear = markerTriggered;
    if (markerTriggered) {
        // 已经识别到黑线：记录的编码器值就是最终要回到的位置。
        alignmentPhase = AlignmentPhase::ReturnToMarker;
        alignmentReturnDirection = -signOfSpeed(baseSpeed);
    } else {
        // 尚未识别到黑线：从反向开始搜索。
        alignmentPhase = AlignmentPhase::FirstDirection;
        alignmentFirstDirection = signOfSpeed(baseSpeed);
    }
    resetMarkerDetector();
}

int64_t alignmentTravelDistance() {
    const int64_t leftDelta =
        Encoder::getLeftTotal() - alignmentPhaseStartLeft;
    const int64_t rightDelta =
        Encoder::getRightTotal() - alignmentPhaseStartRight;
    return maxInt64(absInt64(leftDelta), absInt64(rightDelta));
}

void finishAlignment() {
    Motor::emergencyStop();
    alignmentPhase = AlignmentPhase::None;
    alignmentSettleCycles = 0U;
    alignmentWaitForMarkerClear = false;
    currentState = RunState::Stopped;
}

void processAlignment() {
    if (alignmentSettleCycles > 0U) {
        Motor::emergencyStop();
        --alignmentSettleCycles;
        return;
    }

    if (alignmentPhase == AlignmentPhase::ReturnToMarker) {
        if (alignmentWaitForMarkerClear) {
            // 先离开刚才触发停车的黑线，避免把同一条线重复当成回线目标。
            if (isContiguousStopPattern(Tracker::readBlackRaw())) {
                MotorControl::straightByEncoder(
                    static_cast<float>(alignmentReturnDirection) *
                    H_TRACK_SINGLE_SEARCH_SPEED);
                return;
            }

            alignmentWaitForMarkerClear = false;
            resetMarkerDetector();
        }

        // 最终停车条件只能是重新识别到允许的黑线组合。
        if (returnMarkerEvent(2U)) {
            finishAlignment();
            return;
        }

        const int64_t leftError =
            alignmentMarkerLeft - Encoder::getLeftTotal();
        const int64_t rightError =
            alignmentMarkerRight - Encoder::getRightTotal();

        // 以误差较大的车轮决定共同直线修正方向，避免一侧已经回到
        // 目标位置时，另一侧仍未回到记录的黑线位置。误差很小时
        // 保持上一次方向继续寻找黑线，不能仅凭编码器值停车。
        const int64_t correctionError =
            absInt64(leftError) >= absInt64(rightError)
                ? leftError
                : rightError;
        if (absInt64(correctionError) > H_TRACK_SINGLE_RETURN_TOLERANCE) {
            alignmentReturnDirection = correctionError < 0 ? -1 : 1;
        }
        MotorControl::straightByEncoder(
            static_cast<float>(alignmentReturnDirection) *
            H_TRACK_SINGLE_SEARCH_SPEED);
        return;
    }

    if (returnMarkerEvent(1U)) {
        // 搜索阶段刚识别到黑线，记录这一刻的编码器位置，下一周期
        // 进入ReturnToMarker，修正停车惯性带来的位置偏差。
        alignmentMarkerLeft = Encoder::getLeftTotal();
        alignmentMarkerRight = Encoder::getRightTotal();
        alignmentReturnDirection = -alignmentFirstDirection;
        alignmentPhase = AlignmentPhase::ReturnToMarker;
        resetMarkerDetector();
        Motor::emergencyStop();
        return;
    }

    const int64_t searchLimit =
        alignmentPhase == AlignmentPhase::FirstDirection
            ? H_TRACK_SINGLE_SEARCH_RANGE
            : 2LL * H_TRACK_SINGLE_SEARCH_RANGE;
    if (alignmentTravelDistance() >= searchLimit) {
        if (alignmentPhase == AlignmentPhase::FirstDirection) {
            alignmentPhase = AlignmentPhase::OppositeDirection;
            alignmentPhaseStartLeft = Encoder::getLeftTotal();
            alignmentPhaseStartRight = Encoder::getRightTotal();
            resetMarkerDetector();
            return;
        }

        finishAlignment();
        return;
    }

    const int8_t direction =
        alignmentPhase == AlignmentPhase::FirstDirection
            ? alignmentFirstDirection
            : -alignmentFirstDirection;
    MotorControl::straightByEncoder(
        static_cast<float>(direction) * H_TRACK_SINGLE_SEARCH_SPEED);
}

int64_t getLeftDistanceFromStart() {
    return Encoder::getLeftTotal() - startLeftTotal;
}

int64_t getRightDistanceFromStart() {
    return Encoder::getRightTotal() - startRightTotal;
}

void updateDistanceTargetsFromBluetooth() {
    // H题单车测试：滑块1/2分别作为左右目标脉冲的加减偏移量。
    // 菜单 7 修改的是 Tuning::hTrackLeftDistanceTarget/RightDistanceTarget。
    lapLeftDistance = Tuning::hTrackLeftDistanceTarget +
                      static_cast<int64_t>(Tuning::bluetoothSlider1);
    lapRightDistance = Tuning::hTrackRightDistanceTarget +
                       static_cast<int64_t>(Tuning::bluetoothSlider2);
    lapTargetsReady = lapLeftDistance > 0 && lapRightDistance > 0;
}

void runLineTracking(const float baseSpeed,
                     const uint8_t trackPidId,
                     const bool preventReverse) {
    if (baseSpeed == 0.0f) {
        MotorControl::stop();
        return;
    }

    if (preventReverse) {
        MotorControl::lineTrackNoReverse(baseSpeed, trackPidId);
    } else {
        MotorControl::lineTrack(baseSpeed, trackPidId);
    }
}

float singleCarStopSeconds() {
    return static_cast<float>(H_TRACK_SINGLE_STOP_RAMP_TIME_MS) / 1000.0f;
}

float singleCarSpeedForRemainingDistance(const float baseSpeed,
                                         const int64_t remainingDistance) {
    const float requestedSpeed = baseSpeed >= 0.0f ? baseSpeed : -baseSpeed;
    if (requestedSpeed == 0.0f) {
        return 0.0f;
    }

    // T2起步直接给目标速度，不采用T4的缓启动斜坡。
    if (singleCarCommandedSpeed <= 0.0f) {
        singleCarCommandedSpeed = requestedSpeed;
        return singleCarCommandedSpeed;
    }

    const float stopSeconds = singleCarStopSeconds();
    const float deceleration = requestedSpeed / stopSeconds;
    const float periodSeconds =
        static_cast<float>(H_TRACK_SINGLE_CONTROL_PERIOD_MS) / 1000.0f;
    const float brakingDistance =
        (singleCarCommandedSpeed * singleCarCommandedSpeed) /
        (2.0f * deceleration);

    if (static_cast<float>(remainingDistance) > brakingDistance) {
        singleCarCommandedSpeed = requestedSpeed;
        return singleCarCommandedSpeed;
    }

    const float distanceLimitedSpeed = std::sqrt(
        2.0f * deceleration * static_cast<float>(remainingDistance));
    const float speedStep = deceleration * periodSeconds;
    const float nextSpeed = singleCarCommandedSpeed - speedStep;
    singleCarCommandedSpeed = nextSpeed > distanceLimitedSpeed
                                  ? nextSpeed
                                  : distanceLimitedSpeed;
    if (singleCarCommandedSpeed < 0.0f) {
        singleCarCommandedSpeed = 0.0f;
    }
    return singleCarCommandedSpeed;
}

float rampSpeed(const float currentSpeed,
                const float targetSpeed,
                const float stepUp,
                const float stepDown) {
    if (currentSpeed < targetSpeed) {
        return minFloat(currentSpeed + stepUp, targetSpeed);
    }

    return maxFloat(currentSpeed - stepDown, targetSpeed);
}

int64_t getRemainingBallDistance() {
    const int64_t leftRemaining = maxInt64(
        0,
        ballLeftDistance - absInt64(getLeftDistanceFromStart()));
    const int64_t rightRemaining = maxInt64(
        0,
        ballRightDistance - absInt64(getRightDistanceFromStart()));
    return leftRemaining < rightRemaining ? leftRemaining : rightRemaining;
}
} // namespace

namespace HTrackTask {

void setBallDistance(int64_t left, int64_t right) {
    ballLeftDistance = left;
    ballRightDistance = right;
    ballTargetsReady = left > 0 && right > 0;
}

void init() {
    currentMode = RunMode::None;
    currentState = RunState::Idle;
    requestedLapCount = 0U;
    completedLapCount = 0U;
    resetMarkerDetector();
    measuredLeftPulseSum = 0;
    measuredRightPulseSum = 0;
    lapLeftDistance = H_TRACK_LEFT_DISTANCE_TARGET;
    lapRightDistance = H_TRACK_RIGHT_DISTANCE_TARGET;
    ballLeftDistance = H_TRACK_BALL_LEFT_DISTANCE_TARGET;
    ballRightDistance = H_TRACK_BALL_RIGHT_DISTANCE_TARGET;
    startLeftTotal = 0;
    startRightTotal = 0;
    ballCommandedSpeed = 0.0f;
    ballSpeedSign = 1.0f;
    singleCarCommandedSpeed = 0.0f;
    alignmentFirstDirection = 1;
    alignmentReturnDirection = 1;
    alignmentPhaseStartLeft = 0;
    alignmentPhaseStartRight = 0;
    alignmentMarkerLeft = 0;
    alignmentMarkerRight = 0;
    alignmentPhase = AlignmentPhase::None;
    alignmentTrigger = AlignmentTrigger::Marker;
    alignmentSettleCycles = 0U;
    alignmentWaitForMarkerClear = false;
    lapTargetsReady = lapLeftDistance > 0 && lapRightDistance > 0;
    ballTargetsReady = ballLeftDistance > 0 && ballRightDistance > 0;
    Tuning::hTrackStartRequest = false;
    Tuning::hTrackStopRequest = false;
    Tuning::hTrackMarkerEvent = false;
    Tuning::hTrackMarkerRaw = 0U;
    Tuning::hTrackMarkerPhase = 0U;
    Tuning::hTrackMarkerReason = 0U;
    Tuning::hTrackEncoderStopEvent = false;
    // 当前H题测试把滑块1/2用作左右目标偏移，初始偏移为0。
    Tuning::bluetoothSlider1 = 0.0f;
    Tuning::bluetoothSlider2 = 0.0f;
    MotorControl::stop();
}

void measureField(const float baseSpeed,
                  const uint8_t lapCount,
                  const uint8_t trackPidId) {
    if (lapCount == 0U) {
        Motor::emergencyStop();
        currentState = RunState::Error;
        return;
    }

    if (currentMode != RunMode::Measure) {
        enterMode(RunMode::Measure, trackPidId);
        requestedLapCount = lapCount;
        completedLapCount = 0U;
        measuredLeftPulseSum = 0;
        measuredRightPulseSum = 0;
        lapTargetsReady = false;
    }

    if (currentState == RunState::Stopped || currentState == RunState::Error) {
        Motor::emergencyStop();
        return;
    }

    if (currentState == RunState::WaitStart) {
        // 测量阶段由蓝牙KEY1人工确认起点，不再等待循迹模块识别3456。
        consumeRequest(Tuning::hTrackStopRequest);
        if (consumeRequest(Tuning::hTrackStartRequest)) {
            startFromMarker();
        }
        return;
    }

    if (currentState != RunState::Running) {
        return;
    }

    // 蓝牙KEY2人工确认已经回到3456，结束当前一圈。
    if (consumeRequest(Tuning::hTrackStopRequest)) {
        Motor::emergencyStop();
        measuredLeftPulseSum += absInt64(getLeftDistanceFromStart());
        measuredRightPulseSum += absInt64(getRightDistanceFromStart());
        ++completedLapCount;

        if (completedLapCount >= requestedLapCount) {
            lapLeftDistance = measuredLeftPulseSum /
                              static_cast<int64_t>(requestedLapCount);
            lapRightDistance = measuredRightPulseSum /
                               static_cast<int64_t>(requestedLapCount);
            lapTargetsReady = true;
            finishByEmergencyStop();
            return;
        }

        currentState = RunState::WaitStart;
        return;
    }

    runLineTracking(baseSpeed, trackPidId, false);
}

void singleCarTrack(const float baseSpeed, const uint8_t trackPidId) {
    updateDistanceTargetsFromBluetooth();

    if (!lapTargetsReady || lapLeftDistance <= 0 || lapRightDistance <= 0) {
        Motor::emergencyStop();
        currentMode = RunMode::SingleCar;
        currentState = RunState::Error;
        return;
    }

    if (currentMode != RunMode::SingleCar) {
        enterMode(RunMode::SingleCar, trackPidId);
    }

    if (currentState == RunState::Error) {
        Motor::emergencyStop();
        return;
    }

    if (currentState == RunState::Stopped) {
        // KEY2优先：清掉可能残留的启动请求，保持急停状态。
        if (consumeRequest(Tuning::hTrackStopRequest)) {
            consumeRequest(Tuning::hTrackStartRequest);
            Motor::emergencyStop();
        } else if (consumeRequest(Tuning::hTrackStartRequest)) {
            resetMarkerDetector();
            startFromMarker();
        } else {
            Motor::emergencyStop();
        }
        return;
    }

    if (currentState == RunState::Aligning) {
        processAlignment();
        return;
    }

    if (currentState == RunState::WaitStart) {
        // 等待开始时KEY2仅确认保持停车，不能遗留到下一次启动。
        if (consumeRequest(Tuning::hTrackStopRequest)) {
            consumeRequest(Tuning::hTrackStartRequest);
            Motor::emergencyStop();
        } else if (consumeRequest(Tuning::hTrackStartRequest)) {
            startFromMarker();
        }
        return;
    }

    if (currentState != RunState::Running) {
        return;
    }

    // KEY2为人工急停，优先级高于自动距离停车，防止电机继续转动。
    if (consumeRequest(Tuning::hTrackStopRequest)) {
        consumeRequest(Tuning::hTrackStartRequest);
        finishByEmergencyStop();
        return;
    }
    // 运行过程中KEY1不参与控制，避免残留请求在停车后误启动下一圈。
    consumeRequest(Tuning::hTrackStartRequest);

    const double leftRatio =
        static_cast<double>(absInt64(getLeftDistanceFromStart())) /
        static_cast<double>(lapLeftDistance);
    const double rightRatio =
        static_cast<double>(absInt64(getRightDistanceFromStart())) /
        static_cast<double>(lapRightDistance);
    const double progress = (leftRatio + rightRatio) / 2.0;
    const bool leftTargetReached = leftRatio >= 1.0;
    const bool rightTargetReached = rightRatio >= 1.0;

    // 超过阈值后优先用黑线停车标志（用户指定的 pattern），黑线优先于编码器 100%。
    // || 用 rightRatio（增长快），阈值>1 让接近终点才检查。
    const bool nearTarget =
        leftRatio > H_TRACK_SINGLE_MARKER_MIN_PROGRESS ||
        rightRatio > H_TRACK_SINGLE_MARKER_MIN_PROGRESS;
    if (nearTarget) {
        if (markerStopEvent()) {
            startAlignment(baseSpeed,
                           true,
                           Encoder::getLeftTotal(),
                           Encoder::getRightTotal(),
                           AlignmentTrigger::Marker);
            return;
        }
    }

    // 正常停车以左右轮各自达到目标为准，避免一侧提前时平均值误判。
    if (leftTargetReached && rightTargetReached) {
        Tuning::hTrackEncoderStopEvent = true;
        startAlignment(-baseSpeed,
                       false,
                       Encoder::getLeftTotal(),
                       Encoder::getRightTotal(),
                       AlignmentTrigger::Encoder);
        return;
    }

    const int64_t leftRemaining = maxInt64(
        0,
        lapLeftDistance - absInt64(getLeftDistanceFromStart()));
    const int64_t rightRemaining = maxInt64(
        0,
        lapRightDistance - absInt64(getRightDistanceFromStart()));
    const int64_t remainingDistance = maxInt64(leftRemaining, rightRemaining);
    const float commandedSpeed =
        singleCarSpeedForRemainingDistance(baseSpeed, remainingDistance);
    runLineTracking(baseSpeed >= 0.0f ? commandedSpeed : -commandedSpeed,
                    trackPidId,
                    false);
}

bool isSingleCarFinished() {
    return currentMode == RunMode::SingleCar &&
           currentState == RunState::Stopped;
}

bool isBallTrackFinished() {
    return currentMode == RunMode::WithBall &&
           currentState == RunState::Stopped;
}

void trackWithBall(const float baseSpeed, const uint8_t trackPidId) {
    if (!ballTargetsReady || ballLeftDistance <= 0 || ballRightDistance <= 0 ||
        baseSpeed == 0.0f) {
        Motor::emergencyStop();
        currentMode = RunMode::WithBall;
        currentState = RunState::Error;
        return;
    }

    if (currentMode != RunMode::WithBall) {
        enterMode(RunMode::WithBall, trackPidId);
        ballCommandedSpeed = 0.0f;
        ballSpeedSign = baseSpeed < 0.0f ? -1.0f : 1.0f;
    }

    if (currentState == RunState::Error) {
        Motor::emergencyStop();
        return;
    }

    if (currentState == RunState::Stopped) {
        // 停车完成后保持停止，新的KEY1请求可以重新开始一轮。
        if (consumeRequest(Tuning::hTrackStopRequest)) {
            consumeRequest(Tuning::hTrackStartRequest);
            Motor::emergencyStop();
        } else if (consumeRequest(Tuning::hTrackStartRequest)) {
            resetMarkerDetector();
            ballCommandedSpeed = 0.0f;
            ballSpeedSign = baseSpeed < 0.0f ? -1.0f : 1.0f;
            startFromMarker();
        } else {
            MotorControl::stop();
        }
        return;
    }

    if (currentState == RunState::WaitStart) {
        // KEY2仍然是人工急停；正常到终点时才走平滑减速。
        if (consumeRequest(Tuning::hTrackStopRequest)) {
            consumeRequest(Tuning::hTrackStartRequest);
            Motor::emergencyStop();
        } else if (consumeRequest(Tuning::hTrackStartRequest)) {
            ballCommandedSpeed = 0.0f;
            ballSpeedSign = baseSpeed < 0.0f ? -1.0f : 1.0f;
            startFromMarker();
        }
        return;
    }

    if (currentState != RunState::Running) {
        return;
    }

    if (consumeRequest(Tuning::hTrackStopRequest)) {
        consumeRequest(Tuning::hTrackStartRequest);
        finishByEmergencyStop();
        return;
    }

    consumeRequest(Tuning::hTrackStartRequest);

    const int64_t remainingDistance = getRemainingBallDistance();
    const float requestedSpeed = baseSpeed < 0.0f ? -baseSpeed : baseSpeed;
    const float startRampSeconds =
        static_cast<float>(H_TRACK_BALL_START_RAMP_TIME_MS) / 1000.0f;
    const float stopRampSeconds =
        static_cast<float>(H_TRACK_BALL_STOP_RAMP_TIME_MS) / 1000.0f;
    const float periodSeconds =
        static_cast<float>(H_TRACK_BALL_CONTROL_PERIOD_MS) / 1000.0f;
    const float acceleration = requestedSpeed / startRampSeconds;
    const float deceleration = requestedSpeed / stopRampSeconds;

    // 使用实际底盘速度计算刹车距离，避免速度环滞后导致减速启动过晚。
    // 目标速度低于实际速度时，按实际速度估算剩余惯性距离。
    const float measuredSpeed = fabsf(
        Encoder::getChassisSpeed(H_TRACK_BALL_CONTROL_PERIOD_MS));
    const float brakingSpeed = maxFloat(ballCommandedSpeed, measuredSpeed);
    const float brakingDistanceScale =
        H_TRACK_BALL_BRAKING_DISTANCE_SCALE > 1.0f
            ? H_TRACK_BALL_BRAKING_DISTANCE_SCALE
            : 1.0f;
    // 线性减速的理论距离：v² / (2a)。只在剩余距离不足时限制目标速度。
    const float brakingDistance =
        brakingDistanceScale *
        (brakingSpeed * brakingSpeed) /
        (2.0f * deceleration);
    const bool insideStopTolerance =
        remainingDistance <= H_TRACK_BALL_STOP_TOLERANCE;
    float rampTargetSpeed = insideStopTolerance ? 0.0f : requestedSpeed;
    if (!insideStopTolerance &&
        static_cast<float>(remainingDistance) <= brakingDistance) {
        rampTargetSpeed = std::sqrt(
            2.0f * deceleration *
            static_cast<float>(remainingDistance) /
            brakingDistanceScale);
    }

    ballCommandedSpeed = rampSpeed(
        ballCommandedSpeed,
        rampTargetSpeed,
        acceleration * periodSeconds,
        deceleration * periodSeconds);

    if (insideStopTolerance &&
        ballCommandedSpeed <= H_TRACK_BALL_MIN_CREEP_SPEED) {
        ballCommandedSpeed = 0.0f;
        MotorControl::stop();
        currentState = RunState::Stopped;
        return;
    }

    if (!insideStopTolerance &&
        ballCommandedSpeed < H_TRACK_BALL_MIN_CREEP_SPEED) {
        ballCommandedSpeed = H_TRACK_BALL_MIN_CREEP_SPEED;
    }

    runLineTracking(ballSpeedSign * ballCommandedSpeed, trackPidId, false);
}

} // namespace HTrackTask
