#include "BeamController.h"

#include "TuningConfig.h"
#include "Vision.h"
#include "ZdtStepper.h"

#include <cmath>
#include <cstdint>

namespace {

/* ===== 二连杆机构参数（mm 制） ===== */
constexpr float kPipeLength   = 250.0f;  // 水管长度 L
constexpr float kLink1        = 35.0f;   // 下连杆 l₁
constexpr float kLink2        = 40.0f;   // 上连杆 l₂
constexpr float kConnector    = 25.0f;   // 连接件 l₃
constexpr float kMotorHeight  = 85.0f;   // 电机轴心垂直距离 H
constexpr float kMotorX       = 250.0f;  // 电机 x 坐标 xD

/* ===== PD 增益 ===== */
constexpr float kKpDegPerCm  = 0.807f;  // °/cm
constexpr float kKdDegPerCmS = 0.411f;  // °·s/cm

/* ===== 水管倾角限幅 ===== */
constexpr float kTpMinDeg = -25.0f;
constexpr float kTpMaxDeg = 3.0f;

/* ===== 电机转角限幅（留 1° 余量） ===== */
constexpr float kTmMinDeg = -280.0f;
constexpr float kTmMaxDeg = 83.0f;

/* ===== 水平位置对应的电机转角 ===== */
constexpr float kThetaMotorHorizontal = 50.2f;

/* ===== 圆周率（M_PI 在嵌入式下可能未定义） ===== */
constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kRadToDeg = 180.0f / kPi;

/* ===== 内部状态 ===== */
float g_theta_m_current = kThetaMotorHorizontal;  // 当前电机绝对转角(°)
float g_pipe_ref_deg    = 0.0f;                   // 最近 PD 输出
float g_motor_deg       = kThetaMotorHorizontal;  // 最近 IK 输出

/* ---------------------------------------------------------------
 * 逆运动学: θ_p(°) → θ_m(°)
 * 返回 NAN 表示超出机构范围
 * --------------------------------------------------------------- */
float inverseKinematics(const float tpDeg)
{
    const float tp    = tpDeg * kDegToRad;
    const float cosTp = cosf(tp);
    const float sinTp = sinf(tp);

    const float Bx = kPipeLength * cosTp + kConnector * sinTp;
    const float By = kPipeLength * sinTp - kConnector * cosTp;
    const float dx = Bx - kMotorX;
    const float dy = By + kMotorHeight;
    const float d  = sqrtf(dx * dx + dy * dy);

    const float cosArg = (kLink1 * kLink1 + d * d - kLink2 * kLink2) /
                         (2.0f * kLink1 * d);

    if (cosArg > 1.0f || cosArg < -1.0f) {
        return NAN;
    }

    const float phi  = atan2f(dy, dx);
    const float delta = acosf(cosArg);
    const float thetaM = (phi - delta) * kRadToDeg;  // elbow-down 构型

    // 限幅
    if (thetaM > kTmMaxDeg || thetaM < kTmMinDeg) {
        return NAN;
    }

    return thetaM;
}

} // namespace

/* ===== BeamController 类 ===== */

void BeamController::init()
{
    g_theta_m_current = kThetaMotorHorizontal;
    g_pipe_ref_deg    = 0.0f;
    g_motor_deg       = kThetaMotorHorizontal;
}

void BeamController::inject()
{
    const VisionBallState ball = Vision::getBallState();

    // 安全条件：必须检测到钢球 + 步进电机在线已配置
    if (!ball.detected) {
        return;
    }

    const ZdtStepperState stepper = ZdtStepper::getState();
    if (!stepper.online || !stepper.configured) {
        return;
    }

    // 1. 单位转换：mm → cm
    const float sCm    = ball.ball_x_mm / 10.0f;
    const float sDotCm = ball.vel_mm_s  / 10.0f;

    // 2. PD 控制律: θ_p_ref = Kp·s + Kd·ṡ
    float tpRef = kKpDegPerCm * sCm + kKdDegPerCmS * sDotCm;

    // 3. 限幅
    if (tpRef > kTpMaxDeg) {
        tpRef = kTpMaxDeg;
    } else if (tpRef < kTpMinDeg) {
        tpRef = kTpMinDeg;
    }
    g_pipe_ref_deg = tpRef;

    // 4. 逆运动学: θ_p → θ_m
    const float thetaM = inverseKinematics(tpRef);
    if (!std::isfinite(thetaM)) {
        return;  // 超出机构范围，保持当前位置
    }
    g_motor_deg = thetaM;

    // 5. 发送电机转角（偏移到电机零位坐标系）
    //    电机零位 = 机构水平时按 KEY3 清零后的位置
    //    IK 输出 θ_m=50.2° = 水平 → 扣减后 = 0° → ZdtStepper 不动
    //    方向由 TuningConfig.h 宏 BEAM_MOTOR_DIRECTION_SIGN 控制
    ZdtStepper::setAngle(BEAM_MOTOR_DIRECTION_SIGN * (thetaM - kThetaMotorHorizontal));
}

float BeamController::getPipeRefDeg()
{
    return g_pipe_ref_deg;
}

float BeamController::getMotorDeg()
{
    return g_motor_deg;
}

void BeamController::resetToHorizontal()
{
    g_theta_m_current = kThetaMotorHorizontal;
    g_pipe_ref_deg    = 0.0f;
    g_motor_deg       = kThetaMotorHorizontal;

    // 机构物理水平时，将电机当前位置设为零基准
    // 此后 inject() 中 setAngle(θ_m − 50.2°) 自动工作在电机零位坐标系
    ZdtStepper::setCurrentPositionZero();
}
