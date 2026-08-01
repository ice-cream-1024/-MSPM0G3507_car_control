#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include "Base.h"
#include "Pid.h"
#include <stdint.h>

/*
 * 小车运动控制模块。
 * 这一层把 Encoder、Tracker、Imu、PID 和 Motor 组合起来，提供更接近“动作”的接口。
 */
class MotorControl : public Base {
public:
    // 初始化运动控制相关模块：PID、电机、编码器、循迹。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 速度闭环测试入口：leftTargetSpeed/rightTargetSpeed 是左右轮目标速度，单位：脉冲/秒 pps。
    // 实际速度和目标速度会缓存到 Tuning，低优先级调试任务再统一发送 [plot,左目标,左实际,右目标,右实际]。
    static void speedClosedLoopTest(float leftTargetSpeed, float rightTargetSpeed);

    // 速度闭环接口：speed 是基础目标速度，diff 是左右轮目标速度差，单位均为脉冲/秒 pps。
    // 内部换算为 left=speed+diff、right=speed-diff，再分别进入左右速度 PID。
    static void speedClosedLoopBySpeedDiff(float speed, float diff);

    // 仅依靠左右编码器速度 PID 直线行驶。
    // speed 是左右轮共同目标速度，单位：脉冲/秒 pps。
    static void straightByEncoder(float speed);

    // 循迹行驶。Tracker 先算出 diff，再形成左右轮目标速度：left=baseSpeed+diff，right=baseSpeed-diff。
    static void lineTrack(float baseSpeed);

    // 按 H 题任务选择循迹权重：trackPidId=1 为 T2，trackPidId=2 为 T4。
    static void lineTrack(float baseSpeed, uint8_t trackPidId);

    // 带小球循迹：计算差速，但禁止左右轮目标速度反向。
    static void lineTrackNoReverse(float baseSpeed, uint8_t trackPidId);

    // 原地转到指定 yaw 角。targetAngle 单位：度。到达角度误差阈值后停车并返回 true。
    static bool turnToAngle(float targetAngle);

    // 指定角度直线行驶。speed 是基础目标速度，单位：脉冲/秒 pps；targetAngle 是希望保持的 yaw 角，单位：度。
    static void straightWithAngle(float speed, float targetAngle);

    // 按相对角度直线行驶。首次调用锁存当前 yaw；+30 表示右转 30 度，-30 表示左转 30 度。
    static void straightWithRelativeAngle(float speed, float angleOffset);

    // 停车并复位速度 PID、角度 PID、循迹 PID 和本周期编码器脉冲。
    static void stop();

private:
    // 角度 PID 内部函数：输入已经处理过跨 180/-180 的 yaw 误差，输出左右轮速度差。
    static float anglePidByError(tPid *pid, float error);

    // 底层速度闭环入口：给左右轮目标速度 pps，内部读取编码器实际速度并计算 PWM。
    static void moveByTargetSpeed(float leftTargetSpeed, float rightTargetSpeed);

    // 速度闭环公共核心：读取编码器实际速度，计算 PWM，并缓存绘图数据。
    static void speedClosedLoopCore(float leftTargetSpeed, float rightTargetSpeed);
};

#endif // MOTOR_CONTROL_H
