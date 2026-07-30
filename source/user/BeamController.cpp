#include "BeamController.h"

#include "TuningConfig.h"
#include "Vision.h"
#include "ZdtStepper.h"

#include <cmath>

namespace {
constexpr float kPipeLength = 250.0f;
constexpr float kLink1 = 35.0f;
constexpr float kLink2 = 40.0f;
constexpr float kConnector = 25.0f;
constexpr float kMotorHeight = 85.0f;
constexpr float kMotorX = 250.0f;

constexpr float kKpDegPerCm = 0.807f;
constexpr float kKdDegPerCmS = 0.411f;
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
bool calculationValid = false;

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
} // namespace

void BeamController::init()
{
    pipeRefDeg = 0.0f;
    motorDeg = kMotorHorizontalDeg;
    motorCommandDeg = 0.0f;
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

    const float positionCm = ball.ballXMm / 10.0f;
    const float velocityCmPerS = ball.velocityMmPerS / 10.0f;
    float pipeTarget = kKpDegPerCm * positionCm +
                       kKdDegPerCmS * velocityCmPerS;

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
    motorCommandDeg = ZDT_BEAM_DIRECTION_SIGN *
                      (motorTarget - kMotorHorizontalDeg);
    calculationValid = true;
    return true;
}

bool BeamController::inject()
{
    if (!calculateOnly()) {
        return false;
    }

    const ZdtStepperState stepper = ZdtStepper::getState();
    if (!stepper.online || !stepper.enabled || !stepper.configured) {
        return false;
    }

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
