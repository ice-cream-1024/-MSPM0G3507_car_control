#include "../../include/user/HTrackTask.h"

#include "../../include/user/Encoder.h"
#include "../../include/user/Motor.h"
#include "../../include/user/MotorControl.h"
#include "../../include/user/Pid.h"
#include "../../include/user/Tracker.h"
#include "../../include/user/TuningConfig.h"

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

int64_t absInt64(const int64_t value) {
    return value < 0 ? -value : value;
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

void runLineTracking(const float baseSpeed) {
    if (baseSpeed == 0.0f) {
        MotorControl::stop();
        return;
    }

    MotorControl::lineTrack(baseSpeed);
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
    startLeftTotal = 0;
    startRightTotal = 0;
    lapTargetsReady = lapLeftDistance > 0 && lapRightDistance > 0;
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

    runLineTracking(baseSpeed);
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

    runLineTracking(baseSpeed);
}

bool isSingleCarFinished() {
    return currentMode == RunMode::SingleCar &&
           currentState == RunState::Stopped;
}

void trackWithBall(const float baseSpeed, const uint8_t trackPidId) {
    (void) baseSpeed;

    // 当前只保留接口，尚未接入姿态控制和平滑停车。
    // 为避免误调用时小车继续运动，暂时保持停车状态。
    if (currentMode != RunMode::WithBall) {
        enterMode(RunMode::WithBall, trackPidId);
    }
    if (currentState == RunState::Error) {
        Motor::stop();
        return;
    }
    MotorControl::stop();
    currentState = RunState::Idle;
}

} // namespace HTrackTask
