#include "../../include/user/MotorControl.h"

#include "../../include/user/BeamController.h"
#include "../../include/user/Encoder.h"
#include "../../include/user/Imu.h"
#include "../../include/user/Motor.h"
#include "../../include/user/Pid.h"
#include "../../include/user/Tracker.h"
#include "../../include/user/TuningConfig.h"

namespace {
constexpr uint32_t SPEED_SAMPLE_PERIOD_MS = 20U;
constexpr double SPEED_PID_OUTPUT_LIMIT = 9000.0;
bool rightPidModeInitialized = false;
bool rightPidReverseMode = false;
bool relativeAngleInitialized = false;
float relativeAngleCommand = 0.0f;
float relativeAngleTarget = 0.0f;

float absFloat(const float value) {
    return value >= 0.0f ? value : -value;
}
double limitDouble(const double value, const double minValue, const double maxValue) {
    if (value < minValue) {
        return minValue;
    }
    if (value > maxValue) {
        return maxValue;
    }
    return value;
}

void configureRightSpeedPid(const bool reverse) {
    if (rightPidModeInitialized && rightPidReverseMode == reverse) {
        return;
    }

    if (reverse) {
        PID_Set(&EncoderRPid,
                ENCODER_RIGHT_REVERSE_PID_KP,
                ENCODER_RIGHT_REVERSE_PID_KI,
                ENCODER_RIGHT_REVERSE_PID_KD);
    } else {
        PID_Set(&EncoderRPid,
                ENCODER_RIGHT_FORWARD_PID_KP,
                ENCODER_RIGHT_FORWARD_PID_KI,
                ENCODER_RIGHT_FORWARD_PID_KD);
    }

    rightPidReverseMode = reverse;
    rightPidModeInitialized = true;
}

void calculateSpeedPid(tPid *pid,
                       const double actualSpeed,
                       const double targetSpeed,
                       const double integralEnableError) {
    if (pid == nullptr) {
        return;
    }

    pid->actual_val = actualSpeed;
    pid->target_val = targetSpeed;
    pid->err = pid->target_val - pid->actual_val;

    if (absFloat(static_cast<float>(pid->err)) <= integralEnableError) {
        pid->err_sum += pid->err;
    } else {
        pid->err_sum = 0.0;
    }

    if (pid->Ki <= 0.0) {
        pid->err_sum = 0.0;
    }

    pid->output = pid->Kp * pid->err
                + pid->Ki * pid->err_sum
                + pid->Kd * (pid->err - pid->err_last);
    pid->output = limitDouble(pid->output, -SPEED_PID_OUTPUT_LIMIT, SPEED_PID_OUTPUT_LIMIT);
    pid->err_last = pid->err;
}
} // namespace

void MotorControl::init() {
    Pid_Init();
    rightPidModeInitialized = false;
    rightPidReverseMode = false;
    relativeAngleInitialized = false;
    relativeAngleCommand = 0.0f;
    relativeAngleTarget = 0.0f;
    Motor::init();
    Encoder::init();
    Tracker::init();
}

void MotorControl::inject() {}

void MotorControl::speedClosedLoopTest(const float leftTargetSpeed, const float rightTargetSpeed) {
    speedClosedLoopCore(leftTargetSpeed, rightTargetSpeed);
}

void MotorControl::speedClosedLoopBySpeedDiff(const float speed, const float diff) {
    const float leftTargetSpeed = speed + diff;
    const float rightTargetSpeed = speed - diff;
    speedClosedLoopCore(leftTargetSpeed, rightTargetSpeed);
}

void MotorControl::straightByEncoder(const float speed) {
    moveByTargetSpeed(speed, speed);
}

void MotorControl::lineTrack(const float baseSpeed) {
    lineTrack(baseSpeed, 2U);
}

void MotorControl::lineTrack(const float baseSpeed, const uint8_t trackPidId) {
    if (baseSpeed == 0.0f) {
        stop();
        return;
    }

    const float diff = Tracker::getDiff(trackPidId);
    const float leftTargetSpeed = baseSpeed + diff;
    const float rightTargetSpeed = baseSpeed - diff;

    moveByTargetSpeed(leftTargetSpeed, rightTargetSpeed);
}

void MotorControl::lineTrackNoReverse(const float baseSpeed,
                                       const uint8_t trackPidId) {
    if (baseSpeed == 0.0f) {
        stop();
        return;
    }

    const float diff = Tracker::getDiff(trackPidId);
    float leftTargetSpeed = baseSpeed + diff;
    float rightTargetSpeed = baseSpeed - diff;

    /* 起步/带球阶段不允许差速把其中一个轮子推成反向。 */
    if (baseSpeed > 0.0f) {
        if (leftTargetSpeed < 0.0f) {
            leftTargetSpeed = 0.0f;
        }
        if (rightTargetSpeed < 0.0f) {
            rightTargetSpeed = 0.0f;
        }
    } else {
        if (leftTargetSpeed > 0.0f) {
            leftTargetSpeed = 0.0f;
        }
        if (rightTargetSpeed > 0.0f) {
            rightTargetSpeed = 0.0f;
        }
    }

    moveByTargetSpeed(leftTargetSpeed, rightTargetSpeed);
}

bool MotorControl::turnToAngle(const float targetAngle) {
    const float error = Imu::getYawError(targetAngle);

    if (absFloat(error) < ANGLE_TURN_FINISH_ERROR_DEG) {
        PID_Reset(&jiaoduPid);
        Motor::stop();
        return true;
    }

    const float turnSpeed = anglePidByError(&jiaoduPid, error);
    moveByTargetSpeed(-turnSpeed, turnSpeed);

    return false;
}

void MotorControl::straightWithAngle(const float speed, const float targetAngle) {
    if (speed == 0.0f) {
        stop();
        return;
    }

    const float error = Imu::getYawError(targetAngle);
    const float angleDiff = anglePidByError(&straightJiaoduPid, error);

    const float leftTargetSpeed = speed - angleDiff;
    const float rightTargetSpeed = speed + angleDiff;

    moveByTargetSpeed(leftTargetSpeed, rightTargetSpeed);
}

void MotorControl::straightWithRelativeAngle(const float speed, const float angleOffset) {
    if (speed == 0.0f) {
        stop();
        return;
    }

    // 只在首次调用或相对角度改变时建立新目标，避免目标角度随当前 yaw 移动。
    if (!relativeAngleInitialized || absFloat(angleOffset - relativeAngleCommand) > 0.001f) {
        relativeAngleCommand = angleOffset;
        relativeAngleTarget = Imu::yaw() + angleOffset;
        if (relativeAngleTarget > 180.0f) {
            relativeAngleTarget -= 360.0f;
        } else if (relativeAngleTarget < -180.0f) {
            relativeAngleTarget += 360.0f;
        }
        relativeAngleInitialized = true;
        PID_Reset(&straightJiaoduPid);
    }

    straightWithAngle(speed, relativeAngleTarget);
}

void MotorControl::stop() {
    relativeAngleInitialized = false;
    relativeAngleCommand = 0.0f;
    relativeAngleTarget = 0.0f;
    PID_Reset(&EncoderLPid);
    PID_Reset(&EncoderRPid);
    PID_Reset(&jiaoduPid);
    PID_Reset(&straightJiaoduPid);
    Tracker::reset();
    Encoder::reset();
    BeamController::setChassisTargetSpeed(0.0f);
    Motor::stop();
}

float MotorControl::anglePidByError(tPid *pid, const float error) {
    if (pid == nullptr) {
        return 0.0f;
    }

    pid->actual_val = 0.0;
    pid->target_val = error;
    pid->err = error;
    pid->err_sum += error;
    pid->output = pid->Kp * pid->err
                + pid->Ki * pid->err_sum
                + pid->Kd * (pid->err - pid->err_last);
    pid->err_last = pid->err;

    pid->output = pid->output * ANGLE_CONTROL_SIGN;
    return static_cast<float>(pid->output);
}

void MotorControl::moveByTargetSpeed(const float leftTargetSpeed, const float rightTargetSpeed) {
    speedClosedLoopCore(leftTargetSpeed, rightTargetSpeed);
}

void MotorControl::speedClosedLoopCore(const float leftTargetSpeed, const float rightTargetSpeed) {
    BeamController::setChassisTargetSpeed(
        (leftTargetSpeed + rightTargetSpeed) * 0.5f);
    const float leftActualSpeed = Encoder::getLeft(SPEED_SAMPLE_PERIOD_MS);
    const float rightActualSpeed = Encoder::getRight(SPEED_SAMPLE_PERIOD_MS, rightTargetSpeed < 0.0f);

    configureRightSpeedPid(rightTargetSpeed < 0.0f);
    calculateSpeedPid(&EncoderLPid,
                      leftActualSpeed,
                      leftTargetSpeed,
                      ENCODER_LEFT_SPEED_PID_INTEGRAL_ENABLE_ERROR);
    calculateSpeedPid(&EncoderRPid,
                      rightActualSpeed,
                      rightTargetSpeed,
                      ENCODER_RIGHT_SPEED_PID_INTEGRAL_ENABLE_ERROR);

    Motor::move(EncoderLPid.output, EncoderRPid.output);

    Tuning::speedPlotLeftTarget = leftTargetSpeed;
    Tuning::speedPlotLeftActual = leftActualSpeed;
    Tuning::speedPlotLeftPwm = static_cast<float>(EncoderLPid.output);
    Tuning::speedPlotRightTarget = rightTargetSpeed;
    Tuning::speedPlotRightActual = rightActualSpeed;
    Tuning::speedPlotRightPwm = static_cast<float>(EncoderRPid.output);

}

