#ifndef TISMARTCAR_BEAM_CONTROLLER_H
#define TISMARTCAR_BEAM_CONTROLLER_H

#include <cstdint>

#include "Base.h"
#include "Vision.h"

/*
 * 钢球位置到执行机构角度的计算模块。
 *
 * 当前测试阶段只做：
 *   Vision位置 PID + 速度 PID -> 水管参考角 -> 二连杆逆运动学 -> 电机目标角
 * inject() 会在 ZDT 就绪后把目标角度发送给步进电机。
 */
class BeamController : public Base {
public:
    /* 初始化计算结果，默认水平位置。 */
    static void init();

    /* 读取最新Vision数据并完成一次PD和逆运动学计算。 */
    static bool calculateOnly();

    /* 使用指定的Vision帧完成一次计算，保证输出与该帧一一对应。 */
    static bool calculateOnly(const VisionBallState &ball);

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

    /* 底盘实际平均速度，单位：脉冲/秒 pps。 */
    static float getChassisSpeedPps();

    /* 底盘实际加速度，单位：pps/s。 */
    static float getChassisAccelerationPps2();

    /* 最近一次底盘加速度前馈输出，单位：水管角度。 */
    static float getAccelerationFeedforwardDeg();

    /* 设置底盘目标平均速度，供目标加速度前馈使用，单位：pps。 */
    static void setChassisTargetSpeed(float targetSpeedPps);
};

#endif // TISMARTCAR_BEAM_CONTROLLER_H
