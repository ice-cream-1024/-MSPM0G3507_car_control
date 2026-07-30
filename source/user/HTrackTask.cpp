#include "../../include/user/HTrackTask.h"

#include "../../include/user/HTrackConfig.h"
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
};

// bit0为实际最左侧。T2允许三种接近终点的黑线组合。
// 345 = 00011100，456 = 00111000，3456 = 00111100。
constexpr uint8_t kMarker345 = 0x1CU;
constexpr uint8_t kMarker456 = 0x38U;
constexpr uint8_t kMarker3456 = 0x3CU;
constexpr uint8_t kMarkerConfirmCount = H_TRACK_SINGLE_MARKER_CONFIRM_COUNT;

RunMode currentMode = RunMode::None;
RunState currentState = RunState::Idle;
uint8_t requestedLapCount = 0U;
uint8_t completedLapCount = 0U;
uint8_t markerSampleCount = 0U;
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
AlignmentPhase alignmentPhase = AlignmentPhase::None;
int8_t alignmentFirstDirection = 1;
int64_t alignmentPhaseStartLeft = 0;
int64_t alignmentPhaseStartRight = 0;
int64_t alignmentMarkerLeft = 0;
int64_t alignmentMarkerRight = 0;
bool alignmentDirectionPending = false;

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

int8_t signOfSpeed(const float speed) {
    return speed < 0.0f ? -1 : 1;
}

void resetMarkerDetector() {
    markerSampleCount = 0U;
    markerLatched = false;
}

Tuning::HTrackStopReason markerStopEvent() {
    const uint8_t raw = Tracker::readRaw();
    Tuning::HTrackStopReason markerReason = Tuning::HTrackStopReason::None;
    if (raw == kMarker345) {
        markerReason = Tuning::HTrackStopReason::Marker345;
    } else if (raw == kMarker456) {
        markerReason = Tuning::HTrackStopReason::Marker456;
    } else if (raw == kMarker3456) {
        markerReason = Tuning::HTrackStopReason::Marker3456;
    }
    const bool markerPresent = markerReason != Tuning::HTrackStopReason::None;

    if (!markerPresent) {
        markerSampleCount = 0U;
        markerLatched = false;
        return Tuning::HTrackStopReason::None;
    }

    if (markerSampleCount < kMarkerConfirmCount) {
        ++markerSampleCount;
    }

    if (markerSampleCount >= kMarkerConfirmCount && !markerLatched) {
        markerLatched = true;
        return markerReason;
    }

    return Tuning::HTrackStopReason::None;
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
                    H_TRACK_PID_1_KP,
                    H_TRACK_PID_1_KI,
                    H_TRACK_PID_1_KD);
            return true;
        case 2U:
            PID_Set(&TurnErrorPid,
                    H_TRACK_PID_2_KP,
                    H_TRACK_PID_2_KI,
                    H_TRACK_PID_2_KD);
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

void finishByEmergencyStop(
    const Tuning::HTrackStopReason reason = Tuning::HTrackStopReason::None) {
    Motor::emergencyStop();
    if (reason != Tuning::HTrackStopReason::None) {
        Tuning::hTrackStopReason = reason;
    }
    currentState = RunState::Stopped;
}

void startAlignment(const float baseSpeed,
                    const Tuning::HTrackStopReason initialReason,
                    const bool markerTriggered,
                    const int64_t markerLeft,
                    const int64_t markerRight) {
    Motor::emergencyStop();
    currentState = RunState::Aligning;
    alignmentPhase = AlignmentPhase::FirstDirection;
    alignmentPhaseStartLeft = Encoder::getLeftTotal();
    alignmentPhaseStartRight = Encoder::getRightTotal();
    alignmentMarkerLeft = markerLeft;
    alignmentMarkerRight = markerRight;
    alignmentDirectionPending = markerTriggered;
    Tuning::hTrackAlignmentStartReason = initialReason;

    if (!markerTriggered) {
        alignmentFirstDirection = signOfSpeed(baseSpeed);
    }

    resetMarkerDetector();
}

int64_t alignmentTravelDistance() {
    const int64_t leftDelta = Encoder::getLeftTotal() - alignmentPhaseStartLeft;
    const int64_t rightDelta = Encoder::getRightTotal() - alignmentPhaseStartRight;
    return maxInt64(absInt64(leftDelta), absInt64(rightDelta));
}

void finishAlignment(const Tuning::HTrackStopReason reason) {
    Motor::emergencyStop();
    Tuning::hTrackStopReason = reason;
    alignmentPhase = AlignmentPhase::None;
    currentState = RunState::Stopped;
}

void processAlignment(const float baseSpeed) {
    const Tuning::HTrackStopReason markerReason = markerStopEvent();
    if (markerReason != Tuning::HTrackStopReason::None) {
        finishAlignment(markerReason);
        return;
    }

    if (alignmentDirectionPending) {
        const int64_t deltaLeft = Encoder::getLeftTotal() - alignmentMarkerLeft;
        const int64_t deltaRight = Encoder::getRightTotal() - alignmentMarkerRight;
        const int64_t delta = (deltaLeft + deltaRight) / 2;

        // 标志触发后如果车辆继续前冲，就反向寻找；没有明显位移时默认反向寻找。
        alignmentFirstDirection = delta > 0 ? -1 :
                                  (delta < 0 ? 1 : -signOfSpeed(baseSpeed));
        alignmentPhaseStartLeft = Encoder::getLeftTotal();
        alignmentPhaseStartRight = Encoder::getRightTotal();
        alignmentDirectionPending = false;
    }

    const int64_t searchLimit = alignmentPhase == AlignmentPhase::FirstDirection
                                    ? H_TRACK_SINGLE_SEARCH_RANGE
                                    : 2LL * H_TRACK_SINGLE_SEARCH_RANGE;
    if (alignmentTravelDistance() >= searchLimit) {
        if (alignmentPhase == AlignmentPhase::FirstDirection) {
            alignmentPhase = AlignmentPhase::OppositeDirection;
            alignmentPhaseStartLeft = Encoder::getLeftTotal();
            alignmentPhaseStartRight = Encoder::getRightTotal();
            resetMarkerDetector();
        } else {
            finishAlignment(Tuning::HTrackStopReason::AlignTimeout);
        }
        return;
    }

    const int8_t direction = alignmentPhase == AlignmentPhase::FirstDirection
                                 ? alignmentFirstDirection
                                 : -alignmentFirstDirection;
    MotorControl::straightByEncoder(
        static_cast<float>(direction) * H_TRACK_SINGLE_SEARCH_SPEED);
}

void startFromMarker() {
    // 保存启动瞬间的累计值，运行距离始终使用“当前值 - 启动值”。
    // 这样不要求系统上电时编码器累计值为零，也不会破坏全局累计计数。
    startLeftTotal = Encoder::getLeftTotal();
    startRightTotal = Encoder::getRightTotal();
    if (currentMode == RunMode::SingleCar) {
        singleCarCommandedSpeed = 0.0f;
        alignmentPhase = AlignmentPhase::None;
        alignmentDirectionPending = false;
        Tuning::hTrackStopReason = Tuning::HTrackStopReason::None;
        Tuning::hTrackAlignmentStartReason = Tuning::HTrackStopReason::None;
    }
    currentState = RunState::Running;
}

int64_t getLeftDistanceFromStart() {
    return Encoder::getLeftTotal() - startLeftTotal;
}

int64_t getRightDistanceFromStart() {
    return Encoder::getRightTotal() - startRightTotal;
}

void updateDistanceTargetsFromConfig() {
    // T2使用OLED距离调试页调整后的左右目标脉冲。
    lapLeftDistance = HTrackConfig::leftDistanceTarget();
    lapRightDistance = HTrackConfig::rightDistanceTarget();
    lapTargetsReady = lapLeftDistance > 0 && lapRightDistance > 0;
}

void runLineTracking(const float baseSpeed) {
    if (baseSpeed == 0.0f) {
        MotorControl::stop();
        return;
    }

    MotorControl::lineTrack(baseSpeed);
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

void init() {
    currentMode = RunMode::None;
    currentState = RunState::Idle;
    requestedLapCount = 0U;
    completedLapCount = 0U;
    resetMarkerDetector();
    measuredLeftPulseSum = 0;
    measuredRightPulseSum = 0;
    lapLeftDistance = HTrackConfig::leftDistanceTarget();
    lapRightDistance = HTrackConfig::rightDistanceTarget();
    ballLeftDistance = H_TRACK_BALL_LEFT_DISTANCE_TARGET;
    ballRightDistance = H_TRACK_BALL_RIGHT_DISTANCE_TARGET;
    startLeftTotal = 0;
    startRightTotal = 0;
    ballCommandedSpeed = 0.0f;
    ballSpeedSign = 1.0f;
    singleCarCommandedSpeed = 0.0f;
    alignmentPhase = AlignmentPhase::None;
    alignmentFirstDirection = 1;
    alignmentPhaseStartLeft = 0;
    alignmentPhaseStartRight = 0;
    alignmentMarkerLeft = 0;
    alignmentMarkerRight = 0;
    alignmentDirectionPending = false;
    lapTargetsReady = lapLeftDistance > 0 && lapRightDistance > 0;
    ballTargetsReady = ballLeftDistance > 0 && ballRightDistance > 0;
    Tuning::hTrackStartRequest = false;
    Tuning::hTrackStopRequest = false;
    Tuning::hTrackStopReason = Tuning::HTrackStopReason::None;
    Tuning::hTrackAlignmentStartReason = Tuning::HTrackStopReason::None;
    // 当前H题测试把滑块1/2用作左右目标偏移，初始偏移为0。
    Tuning::bluetoothSlider1 = 0.0f;
    Tuning::bluetoothSlider2 = 0.0f;
    Tuning::bluetoothSlider3 =
        static_cast<float>(H_TRACK_SINGLE_STOP_RAMP_TIME_MS) / 1000.0f;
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

    runLineTracking(baseSpeed);
}

void singleCarTrack(const float baseSpeed, const uint8_t trackPidId) {
    updateDistanceTargetsFromConfig();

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
        processAlignment(baseSpeed);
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
        finishByEmergencyStop(Tuning::HTrackStopReason::Key);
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
    const bool leftTargetReached = leftRatio >= 1.0;
    const bool rightTargetReached = rightRatio >= 1.0;

    // 正常停车以左右轮各自达到目标为准，避免一侧提前时平均值误判。
    if (leftTargetReached && rightTargetReached) {
        startAlignment(baseSpeed,
                       Tuning::HTrackStopReason::Encoder,
                       false,
                       Encoder::getLeftTotal(),
                       Encoder::getRightTotal());
        return;
    }

    // 只在接近目标后启用标志急停，避免起点或赛道中间的相同图案误触发。
    const bool nearTarget = leftRatio >= H_TRACK_SINGLE_MARKER_MIN_PROGRESS &&
                            rightRatio >= H_TRACK_SINGLE_MARKER_MIN_PROGRESS;
    const Tuning::HTrackStopReason markerReason =
        nearTarget ? markerStopEvent() : Tuning::HTrackStopReason::None;
    if (markerReason != Tuning::HTrackStopReason::None) {
        startAlignment(baseSpeed,
                       markerReason,
                       true,
                       Encoder::getLeftTotal(),
                       Encoder::getRightTotal());
        return;
    }

    const int64_t leftRemaining = maxInt64(
        0, lapLeftDistance - absInt64(getLeftDistanceFromStart()));
    const int64_t rightRemaining = maxInt64(
        0, lapRightDistance - absInt64(getRightDistanceFromStart()));
    const int64_t remainingDistance = maxInt64(leftRemaining, rightRemaining);
    const float commandedSpeed =
        singleCarSpeedForRemainingDistance(baseSpeed, remainingDistance);
    runLineTracking(baseSpeed >= 0.0f ? commandedSpeed : -commandedSpeed);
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
    if (remainingDistance <= H_TRACK_BALL_STOP_TOLERANCE) {
        ballCommandedSpeed = 0.0f;
        MotorControl::stop();
        currentState = RunState::Stopped;
        return;
    }

    const float requestedSpeed = baseSpeed < 0.0f ? -baseSpeed : baseSpeed;
    const float startRampSeconds =
        static_cast<float>(H_TRACK_BALL_START_RAMP_TIME_MS) / 1000.0f;
    const float stopRampSeconds =
        static_cast<float>(H_TRACK_BALL_STOP_RAMP_TIME_MS) / 1000.0f;
    const float periodSeconds =
        static_cast<float>(H_TRACK_BALL_CONTROL_PERIOD_MS) / 1000.0f;
    const float acceleration = requestedSpeed / startRampSeconds;
    const float deceleration = requestedSpeed / stopRampSeconds;

    // 线性减速的理论距离：v² / (2a)。只在剩余距离不足时限制目标速度。
    const float brakingDistance =
        (ballCommandedSpeed * ballCommandedSpeed) /
        (2.0f * deceleration);
    float rampTargetSpeed = requestedSpeed;
    if (static_cast<float>(remainingDistance) <= brakingDistance) {
        rampTargetSpeed = std::sqrt(
            2.0f * deceleration * static_cast<float>(remainingDistance));
    }

    ballCommandedSpeed = rampSpeed(
        ballCommandedSpeed,
        rampTargetSpeed,
        acceleration * periodSeconds,
        deceleration * periodSeconds);

    if (ballCommandedSpeed < H_TRACK_BALL_MIN_CREEP_SPEED) {
        ballCommandedSpeed = H_TRACK_BALL_MIN_CREEP_SPEED;
    }

    runLineTracking(ballSpeedSign * ballCommandedSpeed);
}

} // namespace HTrackTask
