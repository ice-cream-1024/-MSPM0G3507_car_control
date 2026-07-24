#include "../../include/user/MotorControl.h"

#include "../../include/user/Encoder.h"
#include "../../include/user/Imu.h"
#include "../../include/user/Motor.h"
#include "../../include/user/Pid.h"
#include "../../include/user/Tracker.h"

namespace {
constexpr float TURN_FINISH_ERROR_DEG = 1.0f;
constexpr float ANGLE_OUTPUT_LIMIT = 40.0f;
constexpr float ANGLE_INTEGRAL_LIMIT = 100.0f;
constexpr float ANGLE_CONTROL_SIGN = 1.0f;

float absFloat(const float value) {
    return value >= 0.0f ? value : -value;
}

float clampFloat(const float value, const float low, const float high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

int16_t clampPwm(const double value) {
    if (value > MOTOR_PWM_MAX) {
        return MOTOR_PWM_MAX;
    }
    if (value < -MOTOR_PWM_MAX) {
        return -MOTOR_PWM_MAX;
    }
    return static_cast<int16_t>(value);
}
} // namespace

void MotorControl::init() {
    Pid_Init();
    Motor::init();
    Encoder::init();
    Tracker::init();
}

void MotorControl::inject() {}

void MotorControl::straightByEncoder(const float speed) {
    moveByTargetSpeed(speed, speed);
}

void MotorControl::lineTrack(const float baseSpeed) {
    if (baseSpeed == 0.0f) {
        stop();
        return;
    }

    const float diffLimit = absFloat(baseSpeed) > 1.0f ? absFloat(baseSpeed) - 1.0f : 0.0f;
    Tracker::setDiffLimit(diffLimit);

    const float diff = Tracker::getDiff();
    const float leftTargetSpeed = baseSpeed + diff;
    const float rightTargetSpeed = baseSpeed - diff;

    moveByTargetSpeed(leftTargetSpeed, rightTargetSpeed);
}

bool MotorControl::turnToAngle(const float targetAngle) {
    const float error = Imu::getYawError(targetAngle);

    if (absFloat(error) < TURN_FINISH_ERROR_DEG) {
        PID_Reset(&jiaoduPid);
        Motor::stop();
        return true;
    }

    const float turnSpeed = anglePidByError(error);
    moveByTargetSpeed(-turnSpeed, turnSpeed);

    return false;
}

void MotorControl::straightWithAngle(const float speed, const float targetAngle) {
    if (speed == 0.0f) {
        stop();
        return;
    }

    const float error = Imu::getYawError(targetAngle);
    const float angleDiff = anglePidByError(error);

    const float leftTargetSpeed = speed - angleDiff;
    const float rightTargetSpeed = speed + angleDiff;

    moveByTargetSpeed(leftTargetSpeed, rightTargetSpeed);
}

void MotorControl::stop() {
    PID_Reset(&EncoderLPid);
    PID_Reset(&EncoderRPid);
    PID_Reset(&jiaoduPid);
    Tracker::reset();
    Encoder::reset();
    Motor::stop();
}

float MotorControl::anglePidByError(const float error) {
    jiaoduPid.actual_val = 0.0;
    jiaoduPid.target_val = error;
    jiaoduPid.err = error;
    jiaoduPid.err_sum += error;
    I_limit(&jiaoduPid, -ANGLE_INTEGRAL_LIMIT, ANGLE_INTEGRAL_LIMIT);

    jiaoduPid.output = jiaoduPid.Kp * jiaoduPid.err
                     + jiaoduPid.Ki * jiaoduPid.err_sum
                     + jiaoduPid.Kd * (jiaoduPid.err - jiaoduPid.err_last);
    jiaoduPid.err_last = jiaoduPid.err;

    const float output = static_cast<float>(jiaoduPid.output) * ANGLE_CONTROL_SIGN;
    jiaoduPid.output = clampFloat(output, -ANGLE_OUTPUT_LIMIT, ANGLE_OUTPUT_LIMIT);
    return static_cast<float>(jiaoduPid.output);
}

void MotorControl::moveByTargetSpeed(const float leftTargetSpeed, const float rightTargetSpeed) {
    const int16_t leftActualSpeed = Encoder::getLeft();
    const int16_t rightActualSpeed = Encoder::getRight();

    PID_caculate(&EncoderLPid, leftActualSpeed, leftTargetSpeed);
    PID_caculate(&EncoderRPid, rightActualSpeed, rightTargetSpeed);

    EncoderLPid.output = clampFloat(static_cast<float>(EncoderLPid.output), -MOTOR_PWM_MAX, MOTOR_PWM_MAX);
    EncoderRPid.output = clampFloat(static_cast<float>(EncoderRPid.output), -MOTOR_PWM_MAX, MOTOR_PWM_MAX);

    Motor::move(clampPwm(EncoderLPid.output), clampPwm(EncoderRPid.output));
}
