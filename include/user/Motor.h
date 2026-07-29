#ifndef MOTOR_H
#define MOTOR_H

#include "Base.h"
#include "ti_msp_dl_config.h"

// PWM 物理最大值。对应 Motor PWM 定时器周期，最终占空比只能在 0 ~ MOTOR_PWM_MAX 内。
#define MOTOR_PWM_MAX 10000

/*
 * TB6612 电机底层驱动模块。
 * 这里只负责把 PWM 数值和方向引脚输出到硬件，不做速度 PID、不做循迹、不做角度控制。
 */
class Motor : public Base {
public:
    // 初始化电机输出，默认停车。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 同时设置左右电机 PWM。正数前进，负数后退，0 停止。
    // 这里不做控制层限幅，最终只在 Motor.cpp 的 limitDuty() 做 PWM 物理限幅。
    static void move(double leftPwm, double rightPwm);

    // 立即停止左右电机，并关闭方向引脚。
    static void stop();

    // 使用TB6612主动刹车，适用于循迹停车等需要快速停止的场景。
    static void emergencyStop();

    // 单独设置左电机 PWM。正数前进，负数后退，0 停止。
    static void setLeft(double pwm);

    // 单独设置右电机 PWM。正数前进，负数后退，0 停止。
    static void setRight(double pwm);

private:
    // 最底层 PWM 物理限幅：定时器占空比不能超过 0 ~ MOTOR_PWM_MAX。
    static uint16_t limitDuty(double pwm);
};

#endif // MOTOR_H

