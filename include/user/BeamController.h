#ifndef TISMARTCAR_BEAM_CONTROLLER_H
#define TISMARTCAR_BEAM_CONTROLLER_H

#include <cstdint>

#include "Base.h"
#include "Vision.h"

/*
 * 钢球位置到执行机构角度的计算模块。
 *
 * 当前控制结构：
 *   Vision位置/速度 -> 即时电机角度修正 -> 电机目标角度。
 * 速度为0时目标回到启动时的电机角度基准，不累加历史速度。
 * 不假设电机零点对应水管水平，也不计算固定的水管绝对水平角。
 */
class BeamController : public Base {
public:
    /* 初始化计算结果，默认水平位置。 */
    static void init();

    /* 读取最新Vision数据，计算本次位置/速度控制量，但不推进累计目标。 */
    static bool calculateOnly();

    /* 使用指定Vision帧计算控制量，保证输出与该帧一一对应。 */
    static bool calculateOnly(const VisionBallState &ball);

    /* 计算并在ZDT已就绪时发送目标角度。无有效目标时保持上一次目标。 */
    static bool inject();

    /* 重新同步步进电机协议零点；不代表水管水平。 */
    static bool resetToHorizontal();

    /* 兼容旧接口：当前增量控制不产生水管绝对角度，返回0。 */
    static float getPipeRefDeg();

    /* 当前电机目标角度，单位：度。 */
    static float getMotorDeg();

    /* 当前准备发送给ZDT的累计目标角度，单位：度。 */
    static float getMotorCommandDeg();

    /* 最近一次位置/速度控制产生的电机目标角速度，单位：度/秒。 */
    static float getMotorControlRateDegPerS();

    /* 最近一次计算是否有效。 */
    static bool isCalculationValid();
};

#endif // TISMARTCAR_BEAM_CONTROLLER_H
