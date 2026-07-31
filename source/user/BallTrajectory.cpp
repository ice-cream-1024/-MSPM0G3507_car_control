#include "BallTrajectory.h"

#include "BeamController.h"
#include "TuningConfig.h"
#include "Vision.h"
#include "ZdtStepper.h"

#include <FreeRTOS.h>
#include <task.h>

#include <cmath>

namespace {
BallTrajectoryPhase phase = BallTrajectoryPhase::Idle;
float originMm = 0.0f;
float relativePositionMm = 0.0f;
float targetPositionMm = 0.0f;
float targetVelocityMmPerS = 0.0f;
TickType_t startTick = 0U;
TickType_t phaseStartTick = 0U;
TickType_t holdStartTick = 0U;
bool holdTimerStarted = false;

bool isRunningPhase(const BallTrajectoryPhase currentPhase)
{
    return currentPhase == BallTrajectoryPhase::MovePositive ||
           currentPhase == BallTrajectoryPhase::MoveNegative ||
           currentPhase == BallTrajectoryPhase::HoldNegative ||
           currentPhase == BallTrajectoryPhase::Finished;
}

float cubicPositionBlend(const float progress)
{
    return progress * progress * (3.0f - 2.0f * progress);
}

float cubicVelocityBlend(const float progress)
{
    return 6.0f * progress * (1.0f - progress);
}

float cubicAccelerationBlend(const float progress)
{
    return 6.0f - 12.0f * progress;
}

float clampProgress(const float value)
{
    if (value < 0.0f) {
        return 0.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

void setReference(const float relativeTargetMm,
                  const float velocityMmPerS,
                  const float accelerationMmPerS2)
{
    targetPositionMm = originMm + relativeTargetMm;
    targetVelocityMmPerS = velocityMmPerS;
    BeamController::setTarget(targetPositionMm,
                               targetVelocityMmPerS,
                               accelerationMmPerS2);
}

void enterPhase(const BallTrajectoryPhase nextPhase)
{
    phase = nextPhase;
    phaseStartTick = xTaskGetTickCount();
    holdTimerStarted = false;
    holdStartTick = 0U;
    BeamController::setControlProfile(BeamControlProfile::TrajectoryMove);

    if (phase == BallTrajectoryPhase::HoldNegative ||
        phase == BallTrajectoryPhase::Finished) {
        setReference(BALL_TRAJECTORY_NEGATIVE_TARGET_MM, 0.0f, 0.0f);
    }
}

void updatePositiveReference(const TickType_t now)
{
    const TickType_t duration = pdMS_TO_TICKS(
        BALL_TRAJECTORY_POSITIVE_TIME_MS);
    const float progress = duration == 0U
        ? 1.0f
        : clampProgress(static_cast<float>(now - phaseStartTick) /
                        static_cast<float>(duration));
    const float distance = BALL_TRAJECTORY_POSITIVE_TARGET_MM;
    const float durationSeconds =
        static_cast<float>(BALL_TRAJECTORY_POSITIVE_TIME_MS) / 1000.0f;

    setReference(distance * cubicPositionBlend(progress),
                 distance / durationSeconds * cubicVelocityBlend(progress),
                 distance / (durationSeconds * durationSeconds) *
                     cubicAccelerationBlend(progress));
}

void updateReverseReference(const TickType_t now)
{
    const TickType_t duration = pdMS_TO_TICKS(
        BALL_TRAJECTORY_REVERSE_TIME_MS);
    const float progress = duration == 0U
        ? 1.0f
        : clampProgress(static_cast<float>(now - phaseStartTick) /
                        static_cast<float>(duration));
    const float distance = BALL_TRAJECTORY_NEGATIVE_TARGET_MM -
                           BALL_TRAJECTORY_POSITIVE_TARGET_MM;
    const float durationSeconds =
        static_cast<float>(BALL_TRAJECTORY_REVERSE_TIME_MS) / 1000.0f;

    setReference(BALL_TRAJECTORY_POSITIVE_TARGET_MM +
                     distance * cubicPositionBlend(progress),
                 distance / durationSeconds * cubicVelocityBlend(progress),
                 distance / (durationSeconds * durationSeconds) *
                     cubicAccelerationBlend(progress));
}
} // namespace

void BallTrajectory::init()
{
    phase = BallTrajectoryPhase::Idle;
    originMm = 0.0f;
    relativePositionMm = 0.0f;
    targetPositionMm = 0.0f;
    targetVelocityMmPerS = 0.0f;
    startTick = 0U;
    phaseStartTick = 0U;
    holdStartTick = 0U;
    holdTimerStarted = false;
}

bool BallTrajectory::start()
{
    const VisionBallState ball = Vision::getBallState();
    const ZdtStepperState stepper = ZdtStepper::getState();
    if (!ball.detected || !stepper.online || !stepper.enabled ||
        !stepper.configured) {
        return false;
    }

    originMm = ball.ballXMm;
    relativePositionMm = 0.0f;
    startTick = xTaskGetTickCount();
    phaseStartTick = startTick;
    holdStartTick = 0U;
    holdTimerStarted = false;
    enterPhase(BallTrajectoryPhase::MovePositive);
    return true;
}

void BallTrajectory::stop()
{
    phase = BallTrajectoryPhase::Idle;
    holdTimerStarted = false;
    BeamController::clearTarget();
}

void BallTrajectory::inject()
{
    if (!isRunningPhase(phase)) {
        return;
    }

    const TickType_t now = xTaskGetTickCount();
    if (now - startTick >= pdMS_TO_TICKS(BALL_TRAJECTORY_MAX_TIME_MS)) {
        phase = BallTrajectoryPhase::Timeout;
        BeamController::clearTarget();
        ZdtStepper::stop();
        return;
    }

    const VisionBallState ball = Vision::getBallState();
    if (ball.detected) {
        relativePositionMm = ball.ballXMm - originMm;
    }

    if (phase == BallTrajectoryPhase::MovePositive) {
        updatePositiveReference(now);
        if (now - phaseStartTick >=
            pdMS_TO_TICKS(BALL_TRAJECTORY_POSITIVE_TIME_MS)) {
            enterPhase(BallTrajectoryPhase::MoveNegative);
        }
    } else if (phase == BallTrajectoryPhase::MoveNegative) {
        updateReverseReference(now);
        if (now - phaseStartTick >=
            pdMS_TO_TICKS(BALL_TRAJECTORY_REVERSE_TIME_MS)) {
            enterPhase(BallTrajectoryPhase::HoldNegative);
        }
    } else if (phase == BallTrajectoryPhase::HoldNegative) {
        setReference(BALL_TRAJECTORY_NEGATIVE_TARGET_MM, 0.0f, 0.0f);
        const float finalError =
            relativePositionMm - BALL_TRAJECTORY_NEGATIVE_TARGET_MM;
        if (std::fabs(finalError) <= BALL_TRAJECTORY_POSITION_TOLERANCE_MM &&
            std::fabs(ball.velocityMmPerS) <=
                BALL_TRAJECTORY_FINISH_SPEED_TOLERANCE_MM_PER_S) {
            if (!holdTimerStarted) {
                holdTimerStarted = true;
                holdStartTick = now;
            } else if (now - holdStartTick >=
                       pdMS_TO_TICKS(BALL_TRAJECTORY_HOLD_TIME_MS)) {
                enterPhase(BallTrajectoryPhase::Finished);
            }
        } else {
            holdTimerStarted = false;
        }
    } else if (phase == BallTrajectoryPhase::Finished) {
        setReference(BALL_TRAJECTORY_NEGATIVE_TARGET_MM, 0.0f, 0.0f);
    }
}

bool BallTrajectory::isActive()
{
    return isRunningPhase(phase);
}

BallTrajectoryPhase BallTrajectory::getPhase()
{
    return phase;
}

float BallTrajectory::getRelativePositionMm()
{
    return relativePositionMm;
}

float BallTrajectory::getTargetPositionMm()
{
    return targetPositionMm;
}

float BallTrajectory::getTargetVelocityMmPerS()
{
    return targetVelocityMmPerS;
}
