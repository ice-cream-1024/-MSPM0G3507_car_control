#ifndef MOTOR_H
#define MOTOR_H

#include "Base.h"
#include "ti_msp_dl_config.h"

#define MOTOR_PWM_MAX 10000

class Motor : public Base {
public:
    static void init();
    static void inject();

    static void move(int16_t leftPwm, int16_t rightPwm);
    static void stop();
    static void setLeft(int16_t pwm);
    static void setRight(int16_t pwm);

private:
    static uint16_t limitDuty(int16_t pwm);
};

#endif //MOTOR_H