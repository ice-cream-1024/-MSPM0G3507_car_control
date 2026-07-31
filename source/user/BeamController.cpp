#include "BeamController.h"

#include "TuningConfig.h"
#include "Vision.h"
#include "ZdtStepper.h"

#include <FreeRTOS.h>
#include <task.h>

#include <cmath>

namespace {
constexpr float kPipeLength = 250.0f;
constexpr float kLink1 = 35.0f;
constexpr float kLink2 = 40.0f;
constexpr float kConnector = 25.0f;
constexpr float kMotorHeight = 85.0f;
constexpr float kMotorX = 250.0f;

constexpr float kPipeMinDeg = -25.0f;
constexpr float kPipeMaxDeg = 3.0f;
constexpr float kMotorMinDeg = -280.0f;
constexpr float kMotorMaxDeg = 83.0f;
constexpr float kMotorHorizontalDeg = 50.2f;
constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kRadToDeg = 180.0f / kPi;

float pipeRefDeg = 0.0f;
float motorDeg = kMotorHorizontalDeg;
float motorCommandDeg = 0.0f;
float balanceOutputSign = 1.0f;
int lastPositionSign = 0;
float positionIntegral = 0.0f;
bool calculationValid = false;
bool brakeActive = false;
bool returnActive = false;
bool targetOverrideEnabled = false;
float targetOverridePositionMm = BALL_BALANCE_TARGET_X_MM;
float targetOverrideVelocityMmPerS = 0.0f;
float targetOverrideAccelerationMmPerS2 = 0.0f;
BeamControlProfile controlProfile = BeamControlProfile::Balance;

void readControlTarget(float *positionMm, float *velocityMmPerS,
                       float *accelerationMmPerS2,
                       BeamControlProfile *profile)
{
    if (positionMm == nullptr || velocityMmPerS == nullptr ||
        accelerationMmPerS2 == nullptr || profile == nullptr) {
        return;
    }

    *positionMm = BALL_BALANCE_TARGET_X_MM;
    *velocityMmPerS = 0.0f;
    *accelerationMmPerS2 = 0.0f;
    *profile = BeamControlProfile::Balance;

    taskENTER_CRITICAL();
    if (targetOverrideEnabled) {
        *positionMm = targetOverridePositionMm;
        *velocityMmPerS = targetOverrideVelocityMmPerS;
        *accelerationMmPerS2 = targetOverrideAccelerationMmPerS2;
        *profile = controlProfile;
    }
    taskEXIT_CRITICAL();
}

float inverseKinematics(const float pipeDeg)
{
    const float pipeRad = pipeDeg * kDegToRad;
    const float bx = kPipeLength * cosf(pipeRad) + kConnector * sinf(pipeRad);
    const float by = kPipeLength * sinf(pipeRad) - kConnector * cosf(pipeRad);
    const float dx = bx - kMotorX;
    const float dy = by + kMotorHeight;
    const float distance = sqrtf(dx * dx + dy * dy);

    if (distance <= 0.0f) {
        return NAN;
    }

    const float cosArg = (kLink1 * kLink1 + distance * distance -
                          kLink2 * kLink2) / (2.0f * kLink1 * distance);
    if (cosArg < -1.0f || cosArg > 1.0f) {
        return NAN;
    }

    const float phi = atan2f(dy, dx);
    const float delta = acosf(cosArg);
    const float theta = (phi - delta) * kRadToDeg;
    if (theta < kMotorMinDeg || theta > kMotorMaxDeg) {
        return NAN;
    }
    return theta;
}

float clampUnit(const float value)
{
    if (value < 0.0f) {
        return 0.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

float clampValue(const float value, const float lower, const float upper)
{
    if (value < lower) {
        return lower;
    }
    if (value > upper) {
        return upper;
    }
    return value;
}

void updatePositionIntegral(const VisionBallState &ball,
                            const float targetPositionMm,
                            const BeamControlProfile profile)
{
    if (BALL_BALANCE_POSITION_PID_KI_DEG_PER_CM <= 0.0f ||
        !ball.detected ||
        (profile != BeamControlProfile::Balance &&
         profile != BeamControlProfile::TrajectoryFinal)) {
        positionIntegral = 0.0f;
        return;
    }

    const float positionErrorMm =
        ball.ballXMm - targetPositionMm;
    const bool insidePositionWindow =
        fabsf(positionErrorMm) <= BALL_BALANCE_INTEGRAL_ENABLE_ERROR_MM;
    const bool insideVelocityWindow =
        fabsf(ball.velocityMmPerS) <=
        BALL_BALANCE_INTEGRAL_ENABLE_SPEED_MM_PER_S;

    if (!insidePositionWindow || !insideVelocityWindow) {
        positionIntegral = 0.0f;
        return;
    }

    const float positionErrorCm = positionErrorMm / 10.0f;
    positionIntegral += positionErrorCm * BALL_BALANCE_CONTROL_PERIOD_S;

    const float maxIntegral =
        BALL_BALANCE_INTEGRAL_OUTPUT_LIMIT_DEG /
        BALL_BALANCE_POSITION_PID_KI_DEG_PER_CM;
    positionIntegral = clampValue(positionIntegral,
                                  -maxIntegral,
                                  maxIntegral);
}
} // namespace

void BeamController::init()
{
    pipeRefDeg = 0.0f;
    motorDeg = kMotorHorizontalDeg;
    motorCommandDeg = 0.0f;
    balanceOutputSign = 1.0f;
    lastPositionSign = 0;
    positionIntegral = 0.0f;
    brakeActive = false;
    returnActive = false;
    targetOverrideEnabled = false;
    targetOverridePositionMm = BALL_BALANCE_TARGET_X_MM;
    targetOverrideVelocityMmPerS = 0.0f;
    targetOverrideAccelerationMmPerS2 = 0.0f;
    controlProfile = BeamControlProfile::Balance;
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
        return false;
    }

    float targetPositionMm = BALL_BALANCE_TARGET_X_MM;
    float targetVelocityMmPerS = 0.0f;
    BeamControlProfile profile = BeamControlProfile::Balance;
    float targetAccelerationMmPerS2 = 0.0f;
    readControlTarget(&targetPositionMm, &targetVelocityMmPerS,
                      &targetAccelerationMmPerS2, &profile);

    // 保持当前已验证的纠偏方向：位置误差定义为“当前位置 - 目标位置”。
    const float positionErrorMm =
        ball.ballXMm - targetPositionMm;
    const float positionCm = positionErrorMm / 10.0f;
    const float velocityCmPerS =
        (ball.velocityMmPerS - targetVelocityMmPerS) / 10.0f;

    /*
     * 正负5cm任务使用独立的轨迹控制器：
     *   位置误差负责跟踪xRef，速度误差负责跟踪vRef，
     *   加速度前馈初始为0，只保留接口方便后续标定。
     * 该分支不使用普通平衡模式的积分、反拉或回正逻辑。
     */
    if (profile != BeamControlProfile::Balance) {
        positionIntegral = 0.0f;
        const float trajectoryAccelerationMPerS2 =
            targetAccelerationMmPerS2 / 1000.0f;
        float pipeTarget =
            BALL_TRAJECTORY_POSITION_KP_DEG_PER_CM * positionCm +
            BALL_TRAJECTORY_VELOCITY_KP_DEG_PER_CM_S * velocityCmPerS +
            BALL_TRAJECTORY_ACCELERATION_FF_DEG_PER_M_S2 *
                trajectoryAccelerationMPerS2;

        if (pipeTarget > BALL_TRAJECTORY_PIPE_MAX_DEG) {
            pipeTarget = BALL_TRAJECTORY_PIPE_MAX_DEG;
        } else if (pipeTarget < BALL_TRAJECTORY_PIPE_MIN_DEG) {
            pipeTarget = BALL_TRAJECTORY_PIPE_MIN_DEG;
        }

        const float motorTarget = inverseKinematics(pipeTarget);
        if (!std::isfinite(motorTarget)) {
            calculationValid = false;
            return false;
        }

        brakeActive = false;
        returnActive = false;
        pipeRefDeg = pipeTarget;
        motorDeg = motorTarget;
        motorCommandDeg = balanceOutputSign *
                          (motorTarget - kMotorHorizontalDeg);
        calculationValid = true;
        return true;
    }

#if BALL_BALANCE_CROSSING_SIGN_ENABLE
    int currentPositionSign = 0;
    if (ball.ballXMm > 0.0f) {
        currentPositionSign = 1;
    } else if (ball.ballXMm < 0.0f) {
        currentPositionSign = -1;
    }

    if (currentPositionSign != 0) {
        if (lastPositionSign != 0 &&
            currentPositionSign != lastPositionSign) {
            balanceOutputSign = -balanceOutputSign;
        }
        lastPositionSign = currentPositionSign;
    }
#endif

    /*
     * 位置环和速度环分开计算后相加：
     *   positionOut：小球偏离目标位置时，把水管向回球方向调整；
     *   velocityOut：小球正在运动时，提前提供阻尼，抑制冲过目标点。
     *
     * 当前速度数据直接来自 K230，暂不启用积分和微分，避免视觉噪声
     * 经过积分或微分后放大。后续需要时可分别打开对应宏。
     */
    const float positionOut =
        BALL_BALANCE_POSITION_PID_KP_DEG_PER_CM * positionCm;
    const float positionIntegralOut =
        BALL_BALANCE_POSITION_PID_KI_DEG_PER_CM * positionIntegral;

    /*
     * 只有小球正在向目标靠近时才提前刹车。停止距离越大，越早进入
     * 刹车过渡区；增益采用连续插值，避免在阈值处突然跳变。
     */
    float brakeBlend = 0.0f;
    float returnBlend = 0.0f;
    const float absErrorMm = fabsf(positionErrorMm);
    const float absVelocityMmPerS = fabsf(ball.velocityMmPerS);
    const bool movingTowardTarget =
        positionErrorMm * ball.velocityMmPerS < 0.0f;

    float brakeDecelMmPerS2 = BALL_BALANCE_BRAKE_DECEL_MM_PER_S2;
    float brakeMarginMm = BALL_BALANCE_BRAKE_MARGIN_MM;
    float brakeVelocityGainScale = BALL_BALANCE_BRAKE_VELOCITY_GAIN_SCALE;
    float brakeTransitionMm = BALL_BALANCE_BRAKE_TRANSITION_MM;
    float returnWindowMm = BALL_BALANCE_RETURN_WINDOW_MM;

    const bool useBrakeAndReturn = profile == BeamControlProfile::Balance;
    if (useBrakeAndReturn && movingTowardTarget &&
        brakeDecelMmPerS2 > 0.0f) {
        const float stoppingDistanceMm =
            (absVelocityMmPerS * absVelocityMmPerS) /
            (2.0f * brakeDecelMmPerS2);
        const float brakeEndDistanceMm =
            stoppingDistanceMm + brakeMarginMm;
        const float transitionMm =
            brakeTransitionMm > 0.0f
                ? brakeTransitionMm
                : 1.0f;
        brakeBlend = clampUnit(
            (brakeEndDistanceMm + transitionMm - absErrorMm) /
            transitionMm);

        /*
         * 预测小球在当前速度和估计减速度下的停止位置。
         * 一旦预计停止位置进入目标窗口，就撤销额外刹车增益，
         * 但保留位置项和普通速度反馈，实现快速回正。
         */
        const float predictedStopDistanceMm =
            ball.velocityMmPerS * absVelocityMmPerS /
            (2.0f * brakeDecelMmPerS2);
        const float predictedStopErrorMm =
            positionErrorMm + predictedStopDistanceMm;
        returnWindowMm =
            returnWindowMm > 0.0f
                ? returnWindowMm
                : 1.0f;
        returnBlend = 1.0f - clampUnit(
            fabsf(predictedStopErrorMm) / returnWindowMm);
    }

    if (!useBrakeAndReturn) {
        brakeBlend = 0.0f;
        returnBlend = 0.0f;
        brakeActive = false;
        returnActive = false;
    }

    const float effectiveBrakeBlend = brakeBlend * (1.0f - returnBlend);
    /* 回正模式优先于反拉模式，两个模式不会同时生效。 */
    if (!returnActive && returnBlend >= 0.75f) {
        returnActive = true;
    } else if (returnActive && returnBlend <= 0.25f) {
        returnActive = false;
    }

    /* 使用滞回，避免速度和位置噪声导致ZDT反复切换速度配置。 */
    if (returnActive) {
        brakeActive = false;
    } else {
        if (!brakeActive && effectiveBrakeBlend >= 0.75f) {
            brakeActive = true;
        } else if (brakeActive && effectiveBrakeBlend <= 0.25f) {
            brakeActive = false;
        }
    }
    const float velocityGainScale =
        1.0f + (brakeVelocityGainScale - 1.0f) *
                   effectiveBrakeBlend;
    const float velocityOut =
        BALL_BALANCE_VELOCITY_PID_KP_DEG_PER_CM_S *
        velocityGainScale * velocityCmPerS;
    float pipeTarget = positionOut + positionIntegralOut + velocityOut;
    float pipeMinDeg = kPipeMinDeg;
    float pipeMaxDeg = kPipeMaxDeg;
    if (profile != BeamControlProfile::Balance) {
        pipeMinDeg = BALL_TRAJECTORY_PIPE_MIN_DEG;
        pipeMaxDeg = BALL_TRAJECTORY_PIPE_MAX_DEG;
    }

    if (pipeTarget > pipeMaxDeg) {
        pipeTarget = pipeMaxDeg;
    } else if (pipeTarget < pipeMinDeg) {
        pipeTarget = pipeMinDeg;
    }

    const float motorTarget = inverseKinematics(pipeTarget);
    if (!std::isfinite(motorTarget)) {
        calculationValid = false;
        return false;
    }

    pipeRefDeg = pipeTarget;
    motorDeg = motorTarget;
    motorCommandDeg = balanceOutputSign *
                      (motorTarget - kMotorHorizontalDeg);
    calculationValid = true;
    return true;
}

bool BeamController::inject()
{
    const ZdtStepperState stepper = ZdtStepper::getState();
    if (!stepper.online || !stepper.enabled || !stepper.configured) {
        return false;
    }

    const VisionBallState ball = Vision::getBallState();
    float targetPositionMm = BALL_BALANCE_TARGET_X_MM;
    float targetVelocityMmPerS = 0.0f;
    BeamControlProfile profile = BeamControlProfile::Balance;
    float targetAccelerationMmPerS2 = 0.0f;
    readControlTarget(&targetPositionMm, &targetVelocityMmPerS,
                      &targetAccelerationMmPerS2, &profile);
    updatePositionIntegral(ball, targetPositionMm, profile);
    if (!calculateOnly(ball)) {
        return false;
    }

    const ZdtStepperMotionMode motionMode =
        profile == BeamControlProfile::TrajectoryReversal
            ? ZdtStepperMotionMode::Normal
            : (returnActive
            ? ZdtStepperMotionMode::Return
            : (brakeActive ? ZdtStepperMotionMode::Brake
                           : ZdtStepperMotionMode::Normal));
    ZdtStepper::setMotionMode(motionMode);

    return ZdtStepper::setAngle(motorCommandDeg);
}

void BeamController::setTarget(const float positionMm,
                               const float velocityMmPerS,
                               const float accelerationMmPerS2)
{
    if (!std::isfinite(positionMm) || !std::isfinite(velocityMmPerS) ||
        !std::isfinite(accelerationMmPerS2)) {
        return;
    }

    taskENTER_CRITICAL();
    targetOverridePositionMm = positionMm;
    targetOverrideVelocityMmPerS = velocityMmPerS;
    targetOverrideAccelerationMmPerS2 = accelerationMmPerS2;
    targetOverrideEnabled = true;
    taskEXIT_CRITICAL();
}

void BeamController::clearTarget()
{
    taskENTER_CRITICAL();
    targetOverrideEnabled = false;
    targetOverridePositionMm = BALL_BALANCE_TARGET_X_MM;
    targetOverrideVelocityMmPerS = 0.0f;
    targetOverrideAccelerationMmPerS2 = 0.0f;
    controlProfile = BeamControlProfile::Balance;
    taskEXIT_CRITICAL();
}

void BeamController::setControlProfile(const BeamControlProfile profile)
{
    taskENTER_CRITICAL();
    controlProfile = profile;
    if (profile != BeamControlProfile::Balance &&
        profile != BeamControlProfile::TrajectoryFinal) {
        brakeActive = false;
        returnActive = false;
    }
    taskEXIT_CRITICAL();
}

float BeamController::getTargetPositionMm()
{
    float target = BALL_BALANCE_TARGET_X_MM;
    taskENTER_CRITICAL();
    if (targetOverrideEnabled) {
        target = targetOverridePositionMm;
    }
    taskEXIT_CRITICAL();
    return target;
}

float BeamController::getTargetVelocityMmPerS()
{
    float target = 0.0f;
    taskENTER_CRITICAL();
    if (targetOverrideEnabled) {
        target = targetOverrideVelocityMmPerS;
    }
    taskEXIT_CRITICAL();
    return target;
}

bool BeamController::resetToHorizontal()
{
    return ZdtStepper::setCurrentPositionZero();
}

float BeamController::getPipeRefDeg()
{
    return pipeRefDeg;
}

float BeamController::getMotorDeg()
{
    return motorDeg;
}

float BeamController::getMotorCommandDeg()
{
    return motorCommandDeg;
}

bool BeamController::isCalculationValid()
{
    return calculationValid;
}

bool BeamController::isBrakeActive()
{
    return brakeActive;
}

bool BeamController::isReturnActive()
{
    return returnActive;
}
