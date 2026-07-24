#ifndef IMU_H
#define IMU_H

#include <stdint.h>

#include "Base.h"

class Imu : public Base {
public:
    static void init();
    static void inject();

    static void calibrateGyro();
    static void calibrateGyroWithLed(uint8_t ledId);
    static void resetYaw();
    static bool update();

    static float yaw();
    static float pitch();
    static float roll();

    static float ax();
    static float ay();
    static float az();

    static float gx();
    static float gy();
    static float gz();

    static float temperature();

    static void sendVofa();
    static void sendHostFrame();

    static float getYawError(float targetYaw);
};

#endif // IMU_H
