#include "HTrackConfig.h"

#include "TuningConfig.h"

#include <FreeRTOS.h>
#include <task.h>

namespace {
int64_t leftTarget = H_TRACK_LEFT_DISTANCE_TARGET;
int64_t rightTarget = H_TRACK_RIGHT_DISTANCE_TARGET;
}

namespace HTrackConfig {

void init()
{
    taskENTER_CRITICAL();
    leftTarget = H_TRACK_LEFT_DISTANCE_TARGET;
    rightTarget = H_TRACK_RIGHT_DISTANCE_TARGET;
    taskEXIT_CRITICAL();
}

int64_t leftDistanceTarget()
{
    int64_t value = 0;
    taskENTER_CRITICAL();
    value = leftTarget;
    taskEXIT_CRITICAL();
    return value;
}

int64_t rightDistanceTarget()
{
    int64_t value = 0;
    taskENTER_CRITICAL();
    value = rightTarget;
    taskEXIT_CRITICAL();
    return value;
}

bool adjustLeftDistance(const int64_t delta)
{
    taskENTER_CRITICAL();
    leftTarget += delta;
    taskEXIT_CRITICAL();
    return true;
}

bool adjustRightDistance(const int64_t delta)
{
    taskENTER_CRITICAL();
    rightTarget += delta;
    taskEXIT_CRITICAL();
    return true;
}

void process()
{
    // 当前只使用RAM参数，不需要后台保存任务。
}

bool loadedFromFlash()
{
    return false;
}

} // namespace HTrackConfig
