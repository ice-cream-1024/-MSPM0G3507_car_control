#ifndef TISMARTCAR_BEAM_CONTROLLER_H
#define TISMARTCAR_BEAM_CONTROLLER_H

#include <cstdint>

#include "Base.h"
#include "Vision.h"

/* BeamController使用的控制阶段。 */
enum class BeamControlProfile : uint8_t {
    Balance,
    TrajectoryMove,
    TrajectoryReversal,
    TrajectoryFinal
};

/*
 * 钢球位置到执行机构角度的计算模块。
 *
 * 当前测试阶段只做：
 *   Vision位置 PID + 速度 PID -> 水管参考角 -> 二连杆逆运动学 -> 电机目标角
 * 不调用ZdtStepper，不向步进电机发送任何运动命令。
 */
class BeamController : public Base {
public:
    /* 初始化计算结果，默认水平位置。 */
    static void init();

    /* 读取最新Vision数据并完成一次PD和逆运动学计算。 */
    static bool calculateOnly();

    /* 使用指定的Vision帧完成一次计算，保证输出与该帧一一对应。 */
    static bool calculateOnly(const VisionBallState &ball);

    /* 设置外部绝对位置和速度目标，供轨迹测试任务使用。 */
    static void setTarget(float positionMm, float velocityMmPerS,
                          float accelerationMmPerS2 = 0.0f);

    /* 清除外部目标，恢复使用 TuningConfig.h 中的固定平衡目标。 */
    static void clearTarget();

    /* 设置轨迹任务当前控制阶段，决定是否启用反拉与回正。 */
    static void setControlProfile(BeamControlProfile profile);

    /* 最近一次计算使用的绝对位置目标和速度目标。 */
    static float getTargetPositionMm();
    static float getTargetVelocityMmPerS();

    /* 计算并在ZDT已就绪时发送目标角度。无有效目标时保持上一次目标。 */
    static bool inject();

    /* 将当前机械水平位置设置为步进电机零点。 */
    static bool resetToHorizontal();

    /* 最近一次计算出的水管目标倾角，单位：度。 */
    static float getPipeRefDeg();

    /* 逆运动学得到的电机绝对角度，单位：度。 */
    static float getMotorDeg();

    /* 按电机零点换算后，未来准备发送给ZDT的目标角度，单位：度。 */
    static float getMotorCommandDeg();

    /* 最近一次计算是否有效。 */
    static bool isCalculationValid();

    /* 最近一次计算是否处于额外反拉刹车阶段。 */
    static bool isBrakeActive();

    /* 最近一次计算是否处于快速回正阶段。 */
    static bool isReturnActive();
};

#endif // TISMARTCAR_BEAM_CONTROLLER_H
