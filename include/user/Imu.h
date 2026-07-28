#ifndef IMU_H
#define IMU_H

#include <stdint.h>

#include "Base.h"

/*
 * ICM45686 IMU 姿态模块。
 * 当前使用 I2C 读取原始加速度/角速度，静止校准陀螺仪零偏，再用 Mahony 解算 yaw/pitch/roll。
 * 建议在 FreeRTOS 任务中固定 5ms 周期调用 update()。
 */
class Imu : public Base {
public:
    // 初始化 IMU 通信、传感器配置和姿态解算状态。
    static void init();

    // 返回 IMU 初始化和设备身份检查是否成功。
    static bool isReady();

    // 预留扩展入口，当前为空。
    static void inject();

    // 静止时采样陀螺仪，计算零偏。校准时车必须静止，否则 yaw 会漂。
    static void calibrateGyro();

    // 带 LED 提示的陀螺仪零偏校准。校准过程中指定 LED 闪烁，结束后熄灭。
    static void calibrateGyroWithLed(uint8_t ledId);

    // 把当前 yaw 作为新的 0 度参考；不重新计算陀螺仪零偏。
    static void resetYaw();

    // 读取一次 IMU 原始数据并更新姿态。成功返回 true，通信或数据异常返回 false。
    static bool update();

    // 获取当前航向角 yaw，单位：度。方向以当前解算和 resetYaw() 参考为准。
    static float yaw();

    // 获取当前俯仰角 pitch，单位：度。
    static float pitch();

    // 获取当前横滚角 roll，单位：度。
    static float roll();

    // 获取最近一次加速度 X 轴原始/换算值，具体单位由 Imu.cpp 当前实现决定。
    static float ax();

    // 获取最近一次加速度 Y 轴原始/换算值，具体单位由 Imu.cpp 当前实现决定。
    static float ay();

    // 获取最近一次加速度 Z 轴原始/换算值，具体单位由 Imu.cpp 当前实现决定。
    static float az();

    // 获取最近一次角速度 X 轴数据，已减去静止零偏。
    static float gx();

    // 获取最近一次角速度 Y 轴数据，已减去静止零偏。
    static float gy();

    // 获取最近一次角速度 Z 轴数据，已减去静止零偏。
    static float gz();

    // 获取 IMU 温度数据，具体单位由芯片驱动换算决定。
    static float temperature();

    // 通过板载 Type-C 串口发送 VOFA 文本格式姿态数据，适合 VOFA 观察曲线。
    static void sendVofa();

    // 通过板载 Type-C 串口发送原始角速度、静止零偏、校准后角速度和校准温度。
    static void sendGyroDebug();

    // 通过板载 Type-C 串口发送上位机二进制帧，格式对齐 ICM45686 模块上位机协议。
    static void sendHostFrame();

    // 计算目标 yaw 与当前 yaw 的最短角度误差，自动处理 180/-180 跨界。
    static float getYawError(float targetYaw);
};

#endif // IMU_H
