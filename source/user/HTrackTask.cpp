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
    Stopped,
    Error,
};

// bit0为实际最左侧，因此3456对应bit2~bit5。
constexpr uint8_t kMarker3456 = 0x3CU;
constexpr uint8_t kMarkerConfirmCount = 3U;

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
    markerSampleCount = 0U;
    markerLatched = false;
}

bool marker3456Event() {
    const bool markerPresent = Tracker::readRaw() == kMarker3456;

    if (!markerPresent) {
        markerSampleCount = 0U;
        markerLatched = false;
        return false;
    }

    if (markerSampleCount < kMarkerConfirmCount) {
        ++markerSampleCount;
    }

    if (markerSampleCount >= kMarkerConfirmCount && !markerLatched) {
        markerLatched = true;
        return true;
    }

    return false;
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

void finishByEmergencyStop() {
    Motor::emergencyStop();
    currentState = RunState::Stopped;
}

void startFromMarker() {
    // 保存启动瞬间的累计值，运行距离始终使用“当前值 - 启动值”。
    // 这样不要求系统上电时编码器累计值为零，也不会破坏全局累计计数。
    startLeftTotal = Encoder::getLeftTotal();
    startRightTotal = Encoder::getRightTotal();
    currentState = RunState::Running;
}

int64_t getLeftDistanceFromStart() {
    return Encoder::getLeftTotal() - startLeftTotal;
}

int64_t getRightDistanceFromStart() {
    return Encoder::getRightTotal() - startRightTotal;
}

void updateDistanceTargetsFromBluetooth() {
    // H题单车测试：滑块1/2分别作为左右目标脉冲的加减偏移量。
    lapLeftDistance = H_TRACK_LEFT_DISTANCE_TARGET +
                      static_cast<int64_t>(Tuning::bluetoothSlider1);
    lapRightDistance = H_TRACK_RIGHT_DISTANCE_TARGET +
                       static_cast<int64_t>(Tuning::bluetoothSlider2);
    lapTargetsReady = lapLeftDistance > 0 && lapRightDistance > 0;
}

void runLineTracking(const float baseSpeed, const uint8_t trackPidId) {
    if (baseSpeed == 0.0f) {
        MotorControl::stop();
        return;
    }

    MotorControl::lineTrack(baseSpeed, trackPidId);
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
    lapLeftDistance = H_TRACK_LEFT_DISTANCE_TARGET;
    lapRightDistance = H_TRACK_RIGHT_DISTANCE_TARGET;
    ballLeftDistance = H_TRACK_BALL_LEFT_DISTANCE_TARGET;
    ballRightDistance = H_TRACK_BALL_RIGHT_DISTANCE_TARGET;
    startLeftTotal = 0;
    startRightTotal = 0;
    ballCommandedSpeed = 0.0f;
    ballSpeedSign = 1.0f;
    lapTargetsReady = lapLeftDistance > 0 && lapRightDistance > 0;
    ballTargetsReady = ballLeftDistance > 0 && ballRightDistance > 0;
    Tuning::hTrackStartRequest = false;
    Tuning::hTrackStopRequest = false;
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

    runLineTracking(baseSpeed, trackPidId);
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

    // 正常停车以左右轮各自达到目标为准，避免一侧提前时平均值误判。
    if (leftTargetReached && rightTargetReached) {
        finishByEmergencyStop();
        return;
    }

    // 3456只作为编码器失效或目标配置异常时的保护，不能在目标前提前停车。
    if (progress >= H_TRACK_MARKER_PROTECTION_PROGRESS && marker3456Event()) {
        finishByEmergencyStop();
        return;
    }

    // 保留 main 分支原有的 T2 速度逻辑，只切换对应任务的循迹权重。
    runLineTracking(baseSpeed, trackPidId);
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

    runLineTracking(ballSpeedSign * ballCommandedSpeed, trackPidId);
}

} // namespace HTrackTask
