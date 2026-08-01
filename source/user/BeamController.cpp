#include "BeamController.h"

#include "TuningConfig.h"
#include "Vision.h"
#include "ZdtStepper.h"
#include "Encoder.h"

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
float chassisSpeedPps = 0.0f;
float chassisAccelerationPps2 = 0.0f;
float chassisTargetSpeedPps = 0.0f;
float chassisPreviousTargetSpeedPps = 0.0f;
float chassisTargetAccelerationPps2 = 0.0f;
float chassisTargetAccelerationFilteredPps2 = 0.0f;
bool chassisTargetSpeedReady = false;
float accelerationFeedforwardDeg = 0.0f;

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

void updateChassisAcceleration()
{
    const float currentSpeedPps =
        Encoder::getChassisSpeed(BALL_BALANCE_CHASSIS_SPEED_SAMPLE_MS);
    const float controlPeriod = BALL_BALANCE_CONTROL_PERIOD_S > 0.0f
                                    ? BALL_BALANCE_CONTROL_PERIOD_S
                                    : 0.020f;

    const float rawAccelerationPps2 =
        (currentSpeedPps - chassisSpeedPps) / controlPeriod;
    const float alpha = clampUnit(
        BALL_BALANCE_CHASSIS_ACCELERATION_FILTER_ALPHA);
    chassisAccelerationPps2 +=
        (rawAccelerationPps2 - chassisAccelerationPps2) * alpha;
    chassisSpeedPps = currentSpeedPps;
    if (!chassisTargetSpeedReady) {
        chassisPreviousTargetSpeedPps = chassisTargetSpeedPps;
        chassisTargetAccelerationPps2 = 0.0f;
        chassisTargetAccelerationFilteredPps2 = 0.0f;
        chassisTargetSpeedReady = true;
    } else {
        chassisTargetAccelerationPps2 =
            (chassisTargetSpeedPps - chassisPreviousTargetSpeedPps) /
            controlPeriod;
        chassisPreviousTargetSpeedPps = chassisTargetSpeedPps;

        const float targetAccelerationAlpha = clampUnit(
            chassisTargetAccelerationPps2 >= 0.0f
                ? BALL_BALANCE_START_ACCELERATION_FILTER_ALPHA
                : BALL_BALANCE_BRAKE_ACCELERATION_FILTER_ALPHA);
        // 进入减速时立即采用当前负目标加速度，避免刹车第一拍从零补偿开始。
        if (chassisTargetAccelerationPps2 < 0.0f &&
            chassisTargetAccelerationFilteredPps2 >= 0.0f) {
            chassisTargetAccelerationFilteredPps2 =
                chassisTargetAccelerationPps2;
        } else if (chassisTargetAccelerationPps2 > 0.0f &&
                   chassisTargetAccelerationFilteredPps2 < 0.0f) {
            // 重新起步时清除减速方向残留，再按起步滤波系数进入正向补偿。
            chassisTargetAccelerationFilteredPps2 = 0.0f;
        }
        chassisTargetAccelerationFilteredPps2 +=
            (chassisTargetAccelerationPps2 -
             chassisTargetAccelerationFilteredPps2) *
            targetAccelerationAlpha;
    }

    const float feedforwardAcceleration =
        chassisTargetAccelerationFilteredPps2;
    float accelerationGain =
        feedforwardAcceleration >= 0.0f
            ? BALL_BALANCE_CHASSIS_ACCELERATION_KA_DEG_PER_PPS_S
            : BALL_BALANCE_CHASSIS_BRAKING_KA_DEG_PER_PPS_S;

    if (feedforwardAcceleration >= 0.0f) {
        const float fullSpeed =
            BALL_BALANCE_CHASSIS_ACCELERATION_GAIN_FULL_SPEED_PPS > 0.0f
                ? BALL_BALANCE_CHASSIS_ACCELERATION_GAIN_FULL_SPEED_PPS
                : 1.0f;
        const float minScale = clampUnit(
            BALL_BALANCE_CHASSIS_ACCELERATION_GAIN_MIN_SCALE);
        // 起步衰减使用速度环目标速度，避免编码器测速抖动导致补偿忽大忽小。
        const float speedRatio = clampUnit(
            fabsf(chassisTargetSpeedPps) / fullSpeed);
        const float speedScale = 1.0f -
            (1.0f - minScale) * speedRatio;
        accelerationGain *= speedScale;
    }
    accelerationFeedforwardDeg =
        BALL_BALANCE_CHASSIS_ACCELERATION_OUTPUT_SIGN *
        accelerationGain * feedforwardAcceleration;
}

void updatePositionIntegral(const VisionBallState &ball)
{
    if (BALL_BALANCE_POSITION_PID_KI_DEG_PER_CM <= 0.0f ||
        !ball.detected) {
        positionIntegral = 0.0f;
        return;
    }

    const float positionErrorMm =
        ball.ballXMm - BALL_BALANCE_TARGET_X_MM;
    const bool insidePositionWindow =
        fabsf(positionErrorMm) <= BALL_BALANCE_INTEGRAL_ENABLE_ERROR_MM;
    const bool insideVelocityWindow =
        fabsf(ball.velocityMmPerS) <=
        BALL_BALANCE_INTEGRAL_ENABLE_SPEED_MM_PER_S;
    const bool chassisStopped =
        fabsf(chassisSpeedPps) <=
        BALL_BALANCE_INTEGRAL_ENABLE_CHASSIS_SPEED_PPS;

    if (!insidePositionWindow || !insideVelocityWindow || !chassisStopped) {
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
    chassisSpeedPps = 0.0f;
    chassisAccelerationPps2 = 0.0f;
    chassisTargetSpeedPps = 0.0f;
    chassisPreviousTargetSpeedPps = 0.0f;
    chassisTargetAccelerationPps2 = 0.0f;
    chassisTargetAccelerationFilteredPps2 = 0.0f;
    chassisTargetSpeedReady = false;
    accelerationFeedforwardDeg = 0.0f;
    calculationValid = false;
}

bool BeamController::calculateOnly()
{
    return calculateOnly(Vision::getBallState());
}

bool BeamController::calculateOnly(const VisionBallState &ball)
{
    updateChassisAcceleration();

    if (!ball.detected) {
        calculationValid = false;
        return false;
    }

    // 保持当前已验证的纠偏方向：位置误差定义为“当前位置 - 目标位置”。
    const float positionErrorMm =
        ball.ballXMm - BALL_BALANCE_TARGET_X_MM;
    const float positionCm = positionErrorMm / 10.0f;
    const float targetPositionCm = BALL_BALANCE_TARGET_X_MM / 10.0f;
    const float velocityCmPerS = ball.velocityMmPerS / 10.0f;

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
    const float absErrorMm = fabsf(positionErrorMm);
    const float positionIntegralOut =
        BALL_BALANCE_POSITION_PID_KI_DEG_PER_CM * positionIntegral;
    /*
     * 只有小球正在向目标靠近时才提前刹车。停止距离越大，越早进入
     * 刹车过渡区；增益采用连续插值，避免在阈值处突然跳变。
     */
    float brakeBlend = 0.0f;
    float returnBlend = 0.0f;
    const float absVelocityMmPerS = fabsf(ball.velocityMmPerS);
    const bool movingTowardTarget =
        positionErrorMm * ball.velocityMmPerS < 0.0f;

    if (movingTowardTarget &&
        BALL_BALANCE_BRAKE_DECEL_MM_PER_S2 > 0.0f) {
        const float stoppingDistanceMm =
            (absVelocityMmPerS * absVelocityMmPerS) /
            (2.0f * BALL_BALANCE_BRAKE_DECEL_MM_PER_S2);
        const float brakeEndDistanceMm =
            stoppingDistanceMm + BALL_BALANCE_BRAKE_MARGIN_MM;
        const float transitionMm =
            BALL_BALANCE_BRAKE_TRANSITION_MM > 0.0f
                ? BALL_BALANCE_BRAKE_TRANSITION_MM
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
            (2.0f * BALL_BALANCE_BRAKE_DECEL_MM_PER_S2);
        const float predictedStopErrorMm =
            positionErrorMm + predictedStopDistanceMm;
        const float returnWindowMm =
            BALL_BALANCE_RETURN_WINDOW_MM > 0.0f
                ? BALL_BALANCE_RETURN_WINDOW_MM
                : 1.0f;
        returnBlend = 1.0f - clampUnit(
            fabsf(predictedStopErrorMm) / returnWindowMm);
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
        1.0f + (BALL_BALANCE_BRAKE_VELOCITY_GAIN_SCALE - 1.0f) *
                   effectiveBrakeBlend;
    const float velocityOut =
        BALL_BALANCE_VELOCITY_PID_KP_DEG_PER_CM_S *
        velocityGainScale * velocityCmPerS;
    const float staticTargetBiasOut =
        BALL_BALANCE_STATIC_TARGET_BIAS_DEG +
        BALL_BALANCE_STATIC_TARGET_SLOPE_DEG_PER_CM * targetPositionCm;
    float pipeTarget = staticTargetBiasOut + positionOut +
                       positionIntegralOut + velocityOut +
                       accelerationFeedforwardDeg;

    if (pipeTarget > kPipeMaxDeg) {
        pipeTarget = kPipeMaxDeg;
    } else if (pipeTarget < kPipeMinDeg) {
        pipeTarget = kPipeMinDeg;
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
    updatePositionIntegral(ball);
    if (!calculateOnly(ball)) {
        return false;
    }

    const ZdtStepperMotionMode motionMode =
        returnActive
            ? ZdtStepperMotionMode::Return
            : (brakeActive ? ZdtStepperMotionMode::Brake
                           : ZdtStepperMotionMode::Normal);
    ZdtStepper::setMotionMode(motionMode);

    return ZdtStepper::setAngle(motorCommandDeg);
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

float BeamController::getChassisSpeedPps()
{
    return chassisSpeedPps;
}

float BeamController::getChassisAccelerationPps2()
{
    return chassisAccelerationPps2;
}

float BeamController::getAccelerationFeedforwardDeg()
{
    return accelerationFeedforwardDeg;
}

void BeamController::setChassisTargetSpeed(const float targetSpeedPps)
{
    chassisTargetSpeedPps = targetSpeedPps;
}
