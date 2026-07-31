#ifndef TISMARTCAR_BALL_TRAJECTORY_H
#define TISMARTCAR_BALL_TRAJECTORY_H

#include <cstdint>

/* 小球 0 -> +5cm -> -5cm 轨迹测试状态。 */
enum class BallTrajectoryPhase : uint8_t {
    Idle,
    MovePositive,
    MoveNegative,
    HoldNegative,
    Finished,
    Timeout
};

/*
 * 小球轨迹测试状态机。
 *
 * 该模块只负责记录K230相对零点、产生位置/速度目标和判断完成。
 * BeamController 仍负责位置/速度混控以及步进电机目标角度计算。
 */
class BallTrajectory {
public:
    static void init();

    /* 记录当前K230位置为相对0点并开始测试。 */
    static bool start();

    /* 立即停止测试并清除BeamController的外部目标。 */
    static void stop();

    /* 在BeamMotorTask中周期调用，建议20ms一次。 */
    static void inject();

    /* 测试是否处于运行或最终保持阶段。 */
    static bool isActive();

    static BallTrajectoryPhase getPhase();
    static float getRelativePositionMm();
    static float getTargetPositionMm();
    static float getTargetVelocityMmPerS();
};

#endif // TISMARTCAR_BALL_TRAJECTORY_H
