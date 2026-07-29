#include "../../include/user/Motor.h"

namespace {
// 实车测试结果：左右电机正负方向都与软件约定相反。
// 外部仍然使用“正 PWM 前进，负 PWM 后退”，这里统一转换到底层方向引脚。
constexpr double LEFT_MOTOR_DIRECTION_SIGN = -1.0;
constexpr double RIGHT_MOTOR_DIRECTION_SIGN = -1.0;
}

void Motor::init() {
    stop();
}

void Motor::inject() {}

void Motor::move(const double leftPwm, const double rightPwm) {
    setLeft(leftPwm);
    setRight(rightPwm);
}

void Motor::stop() {
    DL_TimerA_setCaptureCompareValue(Motor_INST, 0U, GPIO_Motor_C0_IDX);
    DL_TimerA_setCaptureCompareValue(Motor_INST, 0U, GPIO_Motor_C1_IDX);

    DL_GPIO_clearPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
    DL_GPIO_clearPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    DL_GPIO_clearPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
    DL_GPIO_clearPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
}

void Motor::emergencyStop() {
    // TB6612的AIN1=AIN2、BIN1=BIN2时进入短路刹车状态。
    // PWM保持有效，避免PWM为0时驱动器进入高阻滑行状态。
    DL_TimerA_setCaptureCompareValue(Motor_INST, MOTOR_PWM_MAX, GPIO_Motor_C0_IDX);
    DL_TimerA_setCaptureCompareValue(Motor_INST, MOTOR_PWM_MAX, GPIO_Motor_C1_IDX);

    DL_GPIO_setPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
    DL_GPIO_setPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    DL_GPIO_setPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
    DL_GPIO_setPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
}

void Motor::setLeft(const double pwm) {
    const double hardwarePwm = pwm * LEFT_MOTOR_DIRECTION_SIGN;
    const uint16_t duty = limitDuty(hardwarePwm);
    DL_TimerA_setCaptureCompareValue(Motor_INST, duty, GPIO_Motor_C0_IDX);

    if (hardwarePwm > 0.0) {
        DL_GPIO_setPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
        DL_GPIO_clearPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    } else if (hardwarePwm < 0.0) {
        DL_GPIO_clearPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
        DL_GPIO_setPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    } else {
        DL_GPIO_clearPins(MotorDirection_AIN1_PORT, MotorDirection_AIN1_PIN);
        DL_GPIO_clearPins(MotorDirection_AIN2_PORT, MotorDirection_AIN2_PIN);
    }
}

void Motor::setRight(const double pwm) {
    const double hardwarePwm = pwm * RIGHT_MOTOR_DIRECTION_SIGN;
    const uint16_t duty = limitDuty(hardwarePwm);
    DL_TimerA_setCaptureCompareValue(Motor_INST, duty, GPIO_Motor_C1_IDX);

    if (hardwarePwm > 0.0) {
        DL_GPIO_setPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
        DL_GPIO_clearPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
    } else if (hardwarePwm < 0.0) {
        DL_GPIO_clearPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
        DL_GPIO_setPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
    } else {
        DL_GPIO_clearPins(MotorDirection_BIN1_PORT, MotorDirection_BIN1_PIN);
        DL_GPIO_clearPins(MotorDirection_BIN2_PORT, MotorDirection_BIN2_PIN);
    }
}

uint16_t Motor::limitDuty(const double pwm) {
    double duty = pwm >= 0.0 ? pwm : -pwm;

    if (duty >= MOTOR_PWM_MAX) {
        return MOTOR_PWM_MAX;
    }
    if (duty <= 0.0) {
        return 0U;
    }
    return static_cast<uint16_t>(duty);
}

