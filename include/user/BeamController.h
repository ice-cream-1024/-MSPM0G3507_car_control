#ifndef TISMARTCAR_BEAM_CONTROLLER_H
#define TISMARTCAR_BEAM_CONTROLLER_H

#include <cstdint>

#include "Base.h"

/*
 * 二连杆水管执行机构 — 横梁平衡控制器。
 *
 * 控制链路（每 20ms 执行一次）：
 *   Vision.ball_x_mm → s(cm) ─┐
 *   Vision.vel_mm_s  → ṡ(cm/s) ┤
 *                               ├→ [PD] → θ_p_ref(°) → [逆运动学] → θ_m(°) → ZdtStepper
 *                               └──────────────────────────────────────────────────┘
 *
 * 机构参数（二连杆）：
 *   水管长 L=250mm, 下连杆 l₁=35mm, 上连杆 l₂=40mm, 连接件 l₃=25mm
 *   电机轴心 H=85mm, xD=250mm
 *   水平位置 θ_m≈50.2°
 *
 * 用法：
 *   1. init() 后上电 θ_m 初始值 = 50.2°（水平位置）
 *   2. 在 FreeRTOS 任务中每 20ms 调用一次 inject()
 *   3. 内部自动读取 Vision 最新数据、计算 PD+IK、发送 ZdtStepper::setAngle()
 */
class BeamController : public Base {
public:
    /* 初始化内部状态：θ_m 预设为水平位置 50.2°。 */
    static void init();

    /*
     * 控制周期入口（建议 20~50ms）。
     * 读取 Vision 钢球状态 → PD 计算水管倾角参考 → 逆运动学 → 电机转角 → ZdtStepper。
     * 仅在 Vision 检测到钢球且步进电机在线+已配置时输出控制量。
     */
    static void inject();

    /* 最近一次 PD 输出的水管目标倾角，单位：度。调试用。 */
    static float getPipeRefDeg();

    /* 最近一次逆运动学输出的电机绝对转角，单位：度。调试用。 */
    static float getMotorDeg();

    /* 将电机转角内部状态复位到水平位置（50.2°），同时清零 ZdtStepper 位置。 */
    static void resetToHorizontal();
};

#endif // TISMARTCAR_BEAM_CONTROLLER_H
