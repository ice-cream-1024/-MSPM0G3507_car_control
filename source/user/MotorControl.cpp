#include "../../include/user/MotorControl.h"

#include "../../include/user/Encoder.h"
#include "../../include/user/Imu.h"
#include "../../include/user/Motor.h"
#include "../../include/user/Pid.h"
#include "../../include/user/Tracker.h"
#include "../../include/user/TuningConfig.h"

namespace {
constexpr uint32_t SPEED_SAMPLE_PERIOD_MS = 20U;

float absFloat(const float value) {
    return value >= 0.0f ? value : -value;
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

    const float diff = Tracker::getDiff();
    const float leftTargetSpeed = baseSpeed + diff;
    const float rightTargetSpeed = baseSpeed - diff;

    moveByTargetSpeed(leftTargetSpeed, rightTargetSpeed);
}

bool MotorControl::turnToAngle(const float targetAngle) {
    const float error = Imu::getYawError(targetAngle);

    if (absFloat(error) < ANGLE_TURN_FINISH_ERROR_DEG) {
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
    jiaoduPid.output = jiaoduPid.Kp * jiaoduPid.err
                     + jiaoduPid.Ki * jiaoduPid.err_sum
                     + jiaoduPid.Kd * (jiaoduPid.err - jiaoduPid.err_last);
    jiaoduPid.err_last = jiaoduPid.err;

    jiaoduPid.output = jiaoduPid.output * ANGLE_CONTROL_SIGN;
    return static_cast<float>(jiaoduPid.output);
}

void MotorControl::moveByTargetSpeed(const float leftTargetSpeed, const float rightTargetSpeed) {
    const float leftActualSpeed = Encoder::getLeft(SPEED_SAMPLE_PERIOD_MS);
    const float rightActualSpeed = Encoder::getRight(SPEED_SAMPLE_PERIOD_MS);

    PID_caculate(&EncoderLPid, leftActualSpeed, leftTargetSpeed);
    PID_caculate(&EncoderRPid, rightActualSpeed, rightTargetSpeed);

    Motor::move(EncoderLPid.output, EncoderRPid.output);
}

