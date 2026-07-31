#include "BeamController.h"

#include "TuningConfig.h"
#include "Vision.h"
#include "ZdtStepper.h"

#include <cmath>

namespace {
float motorTargetDeg = 0.0f;
float motorControlRateDegPerS = 0.0f;
float motorCommandDeg = 0.0f;
float motorBaseAngleDeg = 0.0f;
bool motorTargetInitialized = false;
bool calculationValid = false;

float actualMotorAngleToCommandAngle(const float actualMotorAngleDeg)
{
    const float scale = ZDT_BEAM_TRANSMISSION_RATIO *
                        ZDT_BEAM_DIRECTION_SIGN;
    if (!std::isfinite(actualMotorAngleDeg) ||
        !std::isfinite(scale) || std::fabs(scale) < 0.0001f) {
        return actualMotorAngleDeg;
    }

    /*
     * ZdtStepper::setAngle 会在底层把上层目标转换为电机坐标。
     * 初始化基准时做反向转换，保证“当前实际角度 + 修正角度”不会
     * 因方向符号不同而在启动瞬间跳动。
     */
    return (actualMotorAngleDeg - ZDT_BEAM_ZERO_OFFSET_DEG) / scale;
}

float calculateMotorControlRate(const VisionBallState &ball)
{
    const float positionErrorCm =
        (ball.ballXMm - BALL_BALANCE_TARGET_X_MM) / 10.0f;
    const float velocityCmPerS = ball.velocityMmPerS / 10.0f;

    return BALL_BALANCE_INCREMENTAL_OUTPUT_SIGN *
           (BALL_BALANCE_INCREMENTAL_POSITION_KP_DEG_S_PER_CM *
                positionErrorCm +
            BALL_BALANCE_INCREMENTAL_VELOCITY_KV_DEG_S_PER_CM_S *
                velocityCmPerS);
}
} // namespace

void BeamController::init()
{
    motorTargetDeg = 0.0f;
    motorControlRateDegPerS = 0.0f;
    motorCommandDeg = 0.0f;
    motorBaseAngleDeg = 0.0f;
    motorTargetInitialized = false;
    calculationValid = false;
}

bool BeamController::calculateOnly()
{
    return calculateOnly(Vision::getBallState());
}

bool BeamController::calculateOnly(const VisionBallState &ball)
{
    if (!ball.detected) {
        calculationValid = false;
        motorControlRateDegPerS = 0.0f;
        return false;
    }

    motorControlRateDegPerS = calculateMotorControlRate(ball);
    /* calculateOnly 不推进目标，只显示当前已经累计的目标角度。 */
    motorCommandDeg = motorTargetDeg;
    calculationValid = true;
    return true;
}

bool BeamController::inject()
{
    const ZdtStepperState stepper = ZdtStepper::getState();
    if (!stepper.online || !stepper.enabled || !stepper.configured) {
        return false;
    }

    /* 第一次就绪时接住电机当前角度，避免控制器启动时跳到固定零点。 */
    if (!motorTargetInitialized) {
        motorBaseAngleDeg =
            actualMotorAngleToCommandAngle(stepper.actualAngleDeg);
        motorTargetDeg = motorBaseAngleDeg;
        motorCommandDeg = motorTargetDeg;
        motorTargetInitialized = true;
    }

    const VisionBallState ball = Vision::getBallState();
    if (!calculateOnly(ball)) {
        /* 未识别到小球时保持上一次电机目标，不人为改成0。 */
        return false;
    }

    /*
     * 速度环只产生当前时刻的角度修正，不再把速度长期积分成目标角度。
     * 因此 V=0 时目标回到启动基准，避免目标角度越积越大后反复过冲。
     */
    motorTargetDeg = motorBaseAngleDeg +
                     motorControlRateDegPerS *
                         BALL_BALANCE_VELOCITY_RESPONSE_TIME_S;
    motorCommandDeg = motorTargetDeg;
    return ZdtStepper::setAngle(motorTargetDeg);
}

bool BeamController::resetToHorizontal()
{
    const bool sent = ZdtStepper::setCurrentPositionZero();
    if (sent) {
        /* 协议零点被外部重置后，下一次注入重新接住当前实际角度。 */
        motorTargetDeg = 0.0f;
        motorCommandDeg = 0.0f;
        motorBaseAngleDeg = 0.0f;
        motorTargetInitialized = false;
    }
    return sent;
}

float BeamController::getPipeRefDeg()
{
    return 0.0f;
}

float BeamController::getMotorDeg()
{
    return motorTargetDeg;
}

float BeamController::getMotorCommandDeg()
{
    return motorCommandDeg;
}

float BeamController::getMotorControlRateDegPerS()
{
    return motorControlRateDegPerS;
}

bool BeamController::isCalculationValid()
{
    return calculationValid;
}
