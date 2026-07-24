#include "../../include/user/Motor.h"

void Motor::init() {
    stop();
}

void Motor::inject() {}

void Motor::move(const int16_t leftPwm, const int16_t rightPwm) {
    setLeft(leftPwm);
    setRight(rightPwm);
}

void Motor::stop() {
    DL_TimerA_setCaptureCompareValue(Motor_INST, MOTOR_PWM_MAX, GPIO_Motor_C0_IDX);
    DL_TimerA_setCaptureCompareValue(Motor_INST, MOTOR_PWM_MAX, GPIO_Motor_C1_IDX);

    DL_GPIO_clearPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
    DL_GPIO_clearPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    DL_GPIO_clearPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
    DL_GPIO_clearPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
}

void Motor::setLeft(const int16_t pwm) {
    const uint16_t duty = limitDuty(pwm);
    DL_TimerA_setCaptureCompareValue(Motor_INST, MOTOR_PWM_MAX - duty, GPIO_Motor_C0_IDX);

    if (pwm > 0) {
        DL_GPIO_setPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
        DL_GPIO_clearPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    } else if (pwm < 0) {
        DL_GPIO_clearPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
        DL_GPIO_setPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    } else {
        DL_GPIO_clearPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
        DL_GPIO_clearPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    }
}

void Motor::setRight(const int16_t pwm) {
    const uint16_t duty = limitDuty(pwm);
    DL_TimerA_setCaptureCompareValue(Motor_INST, MOTOR_PWM_MAX - duty, GPIO_Motor_C1_IDX);

    if (pwm > 0) {
        DL_GPIO_setPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
        DL_GPIO_clearPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
    } else if (pwm < 0) {
        DL_GPIO_clearPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
        DL_GPIO_setPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
    } else {
        DL_GPIO_clearPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
        DL_GPIO_clearPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
    }
}

uint16_t Motor::limitDuty(const int16_t pwm) {
    if (pwm >= MOTOR_PWM_MAX) {
        return MOTOR_PWM_MAX;
    }
    if (pwm <= -MOTOR_PWM_MAX) {
        return MOTOR_PWM_MAX;
    }
    return static_cast<uint16_t>(pwm >= 0 ? pwm : -pwm);
}