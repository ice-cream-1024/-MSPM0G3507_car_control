#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include "Base.h"

class MotorControl : public Base {
public:
    static void init();
    static void inject();

    // Drive straight using only left/right encoder speed closed-loop control.
    static void straightByEncoder(float speed);

    // Line tracking: Tracker calculates diff, then left/right encoder PID controls speed.
    static void lineTrack(float baseSpeed);

    // Turn in place until current yaw reaches targetAngle. Returns true when finished.
    static bool turnToAngle(float targetAngle);

    // Drive forward/backward while holding targetAngle with the IMU yaw loop.
    static void straightWithAngle(float speed, float targetAngle);

    static void stop();

private:
    static float anglePidByError(float error);
    static void moveByTargetSpeed(float leftTargetSpeed, float rightTargetSpeed);
};

#endif //MOTOR_CONTROL_H
