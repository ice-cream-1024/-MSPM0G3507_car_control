#include "HTaskMenu.h"

#include "HTaskMenuFont.h"
#include "Key.h"
#include "Oled.h"
#include "TuningConfig.h"

#include <FreeRTOS.h>
#include <task.h>
#include <cstdio>

namespace {

constexpr TickType_t kKeyDebounceTicks = pdMS_TO_TICKS(30U);
constexpr TickType_t kKey1LongPressTicks = pdMS_TO_TICKS(800U);
constexpr TickType_t kDisplayPeriodTicks = pdMS_TO_TICKS(100U);
constexpr uint8_t kTaskCount = 6U;
constexpr uint8_t kOperationCount = 3U;
constexpr uint8_t kParamCount = 4U;

enum class Screen : uint8_t {
    TaskList,
    TaskOperation,
    TaskInfo,
    Running,
    Finished,
    ParameterTuning
};

const char *taskLabel(const HTaskMenu::TaskId task)
{
    switch (task) {
        case HTaskMenu::TaskId::TrackLapAndStop:
            return "循迹停车";
        case HTaskMenu::TaskId::BallPlusMinusFive:
            return "摆球±5cm";
        case HTaskMenu::TaskId::AToBCenter:
            return "A-B中心";
        case HTaskMenu::TaskId::LapCenter:
            return "一圈中心";
        case HTaskMenu::TaskId::LapAnyPosition:
            return "一圈任意";
        case HTaskMenu::TaskId::ParameterTuning:
            return "Params";
        default:
            return "未知任务";
    }
}

const char *operationLabel(const uint8_t index)
{
    switch (index) {
        case 0U:
            return "开始";
        case 1U:
            return "信息";
        case 2U:
            return "返回";
        default:
            return "";
    }
}

HTaskMenu::TaskId taskFromIndex(const uint8_t index)
{
    return static_cast<HTaskMenu::TaskId>(
        static_cast<uint8_t>(HTaskMenu::TaskId::TrackLapAndStop) + index);
}

uint8_t taskIndex(const HTaskMenu::TaskId task)
{
    return static_cast<uint8_t>(task) -
           static_cast<uint8_t>(HTaskMenu::TaskId::TrackLapAndStop);
}

const char *infoLine1(const HTaskMenu::TaskId task)
{
    switch (task) {
        case HTaskMenu::TaskId::TrackLapAndStop:
            return "时间<=20s";
        case HTaskMenu::TaskId::BallPlusMinusFive:
            return "时间<=5s";
        case HTaskMenu::TaskId::AToBCenter:
            return "A-B<=8s";
        case HTaskMenu::TaskId::LapCenter:
        case HTaskMenu::TaskId::LapAnyPosition:
            return "一圈<=30s";
        case HTaskMenu::TaskId::ParameterTuning:
            return "K3:+ K4:-";
        default:
            return "";
    }
}

const char *infoLine2(const HTaskMenu::TaskId task)
{
    switch (task) {
        case HTaskMenu::TaskId::TrackLapAndStop:
            return "停车<=2cm";
        case HTaskMenu::TaskId::BallPlusMinusFive:
            return "±5cm<=1cm";
        case HTaskMenu::TaskId::AToBCenter:
            return "中心<=1cm";
        case HTaskMenu::TaskId::LapCenter:
            return "中心<=1cm";
        case HTaskMenu::TaskId::LapAnyPosition:
            return "任意<=1cm";
        case HTaskMenu::TaskId::ParameterTuning:
            return "KP1/KP3/L/R";
        default:
            return "";
    }
}

Screen screen = Screen::TaskList;
HTaskMenu::TaskId currentTask = HTaskMenu::TaskId::TrackLapAndStop;
uint8_t operationIndex = 0U;
uint8_t paramIndex = 0U;
bool running = false;
bool hasFinished = false;
TickType_t taskStartTick = 0U;
uint32_t finalElapsedMs = 0U;

bool key1WasDown = false;
bool key2WasDown = false;
bool key3WasDown = false;
bool key4WasDown = false;
TickType_t key1DownTick = 0U;
bool key1LongHandled = false;

bool displayDirty = true;
TickType_t lastDisplayTick = 0U;

uint32_t ticksToMilliseconds(const TickType_t ticks)
{
    return static_cast<uint32_t>(ticks * portTICK_PERIOD_MS);
}

void formatTime(const uint32_t milliseconds, char *out, const size_t outSize)
{
    const uint32_t seconds = milliseconds / 1000U;
    const uint32_t centiseconds = (milliseconds % 1000U) / 10U;
    std::snprintf(out, outSize, "%lu.%02lus",
                  static_cast<unsigned long>(seconds),
                  static_cast<unsigned long>(centiseconds));
}

void printTaskTitle(const char *prefix)
{
    Oled::printAscii(0U, 0U, prefix, &afont8x6);
    Oled::print(24U, 0U, taskLabel(currentTask), &hTaskMenuFont16x16);
}

void drawTaskList()
{
    const uint8_t selected = taskIndex(currentTask);
    const uint8_t pageStart = static_cast<uint8_t>((selected / 3U) * 3U);

    Oled::clear();
    Oled::print(0U, 0U, "H题菜单", &hTaskMenuFont16x16);

    char counter[12];
    std::snprintf(counter, sizeof(counter), "%u/%u",
                  static_cast<unsigned>(selected + 1U),
                  static_cast<unsigned>(kTaskCount));
    Oled::printAscii(96U, 4U, counter, &afont8x6);

    for (uint8_t row = 0U; row < 3U; ++row) {
        const uint8_t index = static_cast<uint8_t>(pageStart + row);
        if (index >= kTaskCount) {
            break;
        }

        char prefix[4];
        std::snprintf(prefix, sizeof(prefix), "%c%u ",
                      index == selected ? '>' : ' ',
                      static_cast<unsigned>(index + 2U));
        Oled::printAscii(0U, static_cast<uint8_t>(16U + row * 16U),
                         prefix, &afont8x6);
        Oled::print(24U, static_cast<uint8_t>(16U + row * 16U),
                    taskLabel(taskFromIndex(index)), &hTaskMenuFont16x16);
    }

    Oled::show();
}

void drawTaskOperation()
{
    Oled::clear();
    printTaskTitle("T");

    for (uint8_t row = 0U; row < kOperationCount; ++row) {
        char prefix[3];
        std::snprintf(prefix, sizeof(prefix), "%c ",
                      row == operationIndex ? '>' : ' ');
        Oled::printAscii(0U, static_cast<uint8_t>(16U + row * 16U),
                         prefix, &afont8x6);
        Oled::print(16U, static_cast<uint8_t>(16U + row * 16U),
                    operationLabel(row), &hTaskMenuFont16x16);
    }

    Oled::show();
}

void drawTaskInfo()
{
    Oled::clear();
    Oled::print(0U, 0U, "信息", &hTaskMenuFont16x16);
    char taskText[8];
    std::snprintf(taskText, sizeof(taskText), "T%u",
                  static_cast<unsigned>(currentTask));
    Oled::printAscii(48U, 4U, taskText, &afont8x6);
    Oled::print(0U, 16U, infoLine1(currentTask), &hTaskMenuFont16x16);
    Oled::print(0U, 32U, infoLine2(currentTask), &hTaskMenuFont16x16);
    Oled::printAscii(0U, 52U, "KEY1 LONG:BACK", &afont8x6);
    Oled::show();
}

void drawRunning()
{
    char timeText[20];
    Oled::clear();
    Oled::print(0U, 0U, "运行", &hTaskMenuFont16x16);
    char taskText[8];
    std::snprintf(taskText, sizeof(taskText), "T%u",
                  static_cast<unsigned>(currentTask));
    Oled::printAscii(48U, 4U, taskText, &afont8x6);
    Oled::print(0U, 16U, "时间", &hTaskMenuFont16x16);
    formatTime(HTaskMenu::elapsedMs(), timeText, sizeof(timeText));
    Oled::printAscii(48U, 20U, timeText, &afont8x6);
    Oled::print(0U, 48U, "完成", &hTaskMenuFont16x16);
    Oled::printAscii(48U, 52U, "KEY2", &afont8x6);
    Oled::show();
}

void drawFinished()
{
    char timeText[20];
    Oled::clear();
    Oled::print(0U, 0U, "完成", &hTaskMenuFont16x16);
    char taskText[8];
    std::snprintf(taskText, sizeof(taskText), "T%u",
                  static_cast<unsigned>(currentTask));
    Oled::printAscii(48U, 4U, taskText, &afont8x6);
    Oled::print(0U, 16U, "时间", &hTaskMenuFont16x16);
    formatTime(finalElapsedMs, timeText, sizeof(timeText));
    Oled::printAscii(48U, 20U, timeText, &afont8x6);
    Oled::printAscii(0U, 52U, "KEY1 LONG:BACK", &afont8x6);
    Oled::show();
}

void adjustParam(const uint8_t index, const int8_t sign)
{
    switch (index) {
        case 0U: {
            int64_t v = Tuning::hTrackLeftDistanceTarget + static_cast<int64_t>(sign) * 10LL;
            if (v < 0LL) { v = 0LL; }
            Tuning::hTrackLeftDistanceTarget = v;
            break;
        }
        case 1U: {
            int64_t v = Tuning::hTrackRightDistanceTarget + static_cast<int64_t>(sign) * 10LL;
            if (v < 0LL) { v = 0LL; }
            Tuning::hTrackRightDistanceTarget = v;
            break;
        }
        case 2U: {
            float v = Tuning::hTrackPid1Kp + static_cast<float>(sign) * 1.0f;
            if (v < 0.0f) { v = 0.0f; }
            Tuning::hTrackPid1Kp = v;
            break;
        }
        case 3U: {
            float v = Tuning::hTrackPid3Kp + static_cast<float>(sign) * 1.0f;
            if (v < 0.0f) { v = 0.0f; }
            Tuning::hTrackPid3Kp = v;
            break;
        }
        default:
            break;
    }
}

void drawParameterTuning()
{
    Oled::clear();
    Oled::printAscii(0U, 0U, "T7 Params", &afont8x6);
    Oled::printAscii(80U, 0U, "K3+ K4-", &afont8x6);

    char row[24];

    // Row 1: L 距离
    Oled::printAscii(0U, 16U, paramIndex == 0U ? ">L" : " L", &afont8x6);
    std::snprintf(row, sizeof(row), "%lld",
                  static_cast<long long>(Tuning::hTrackLeftDistanceTarget));
    Oled::printAscii(24U, 16U, row, &afont8x6);

    // Row 2: R 距离
    Oled::printAscii(0U, 28U, paramIndex == 1U ? ">R" : " R", &afont8x6);
    std::snprintf(row, sizeof(row), "%lld",
                  static_cast<long long>(Tuning::hTrackRightDistanceTarget));
    Oled::printAscii(24U, 28U, row, &afont8x6);

    // Row 3: KP1
    Oled::printAscii(0U, 40U, paramIndex == 2U ? ">KP1" : " KP1", &afont8x6);
    std::snprintf(row, sizeof(row), "%.1f", Tuning::hTrackPid1Kp);
    Oled::printAscii(48U, 40U, row, &afont8x6);

    // Row 4: KP3
    Oled::printAscii(0U, 52U, paramIndex == 3U ? ">KP3" : " KP3", &afont8x6);
    std::snprintf(row, sizeof(row), "%.1f", Tuning::hTrackPid3Kp);
    Oled::printAscii(48U, 52U, row, &afont8x6);

    Oled::show();
}

void renderIfNeeded(const TickType_t now)
{
    if (running && (now - lastDisplayTick) >= kDisplayPeriodTicks) {
        displayDirty = true;
    }

    if (!displayDirty) {
        return;
    }

    switch (screen) {
        case Screen::TaskList:
            drawTaskList();
            break;
        case Screen::TaskOperation:
            drawTaskOperation();
            break;
        case Screen::TaskInfo:
            drawTaskInfo();
            break;
        case Screen::Running:
            drawRunning();
            break;
        case Screen::Finished:
            drawFinished();
            break;
        case Screen::ParameterTuning:
            drawParameterTuning();
            break;
        default:
            break;
    }

    lastDisplayTick = now;
    displayDirty = false;
}

void handleKey1(const TickType_t now, const bool key1Down)
{
    if (key1Down && !key1WasDown) {
        key1DownTick = now;
        key1LongHandled = false;
    }

    if (key1Down && !key1LongHandled &&
        (now - key1DownTick) >= kKey1LongPressTicks) {
        key1LongHandled = true;

        if (screen == Screen::TaskOperation || screen == Screen::TaskInfo ||
            screen == Screen::Running || screen == Screen::Finished ||
            screen == Screen::ParameterTuning) {
            screen = Screen::TaskList;
            running = false;
            hasFinished = false;
            finalElapsedMs = 0U;
            displayDirty = true;
        }
    }

    if (!key1Down && key1WasDown && !key1LongHandled &&
        (now - key1DownTick) >= kKeyDebounceTicks) {
        if (screen == Screen::TaskList) {
            currentTask = taskFromIndex(
                static_cast<uint8_t>((taskIndex(currentTask) + 1U) % kTaskCount));
            displayDirty = true;
        } else if (screen == Screen::TaskOperation) {
            operationIndex = static_cast<uint8_t>(
                (operationIndex + 1U) % kOperationCount);
            displayDirty = true;
        } else if (screen == Screen::ParameterTuning) {
            paramIndex = static_cast<uint8_t>((paramIndex + 1U) % kParamCount);
            displayDirty = true;
        }
    }

    key1WasDown = key1Down;
}

void handleKey2(const TickType_t now, const bool key2Down)
{
    if (key2Down && !key2WasDown) {
        if (screen == Screen::TaskList) {
            if (currentTask == HTaskMenu::TaskId::ParameterTuning) {
                screen = Screen::ParameterTuning;
                paramIndex = 0U;
            } else {
                screen = Screen::TaskOperation;
                operationIndex = 0U;
            }
            displayDirty = true;
        } else if (screen == Screen::TaskOperation) {
            if (operationIndex == 0U) {
                running = true;
                hasFinished = false;
                finalElapsedMs = 0U;
                taskStartTick = now;
                screen = Screen::Running;
                displayDirty = true;
            } else if (operationIndex == 1U) {
                screen = Screen::TaskInfo;
                displayDirty = true;
            } else {
                screen = Screen::TaskList;
                displayDirty = true;
            }
        } else if (screen == Screen::TaskInfo) {
            screen = Screen::TaskOperation;
            displayDirty = true;
        } else if (screen == Screen::Running) {
            // 独立测试时用第二次 KEY2 模拟实际任务完成。
            HTaskMenu::finishTask();
        } else if (screen == Screen::Finished) {
            screen = Screen::TaskOperation;
            displayDirty = true;
        } else if (screen == Screen::ParameterTuning) {
            screen = Screen::TaskList;
            displayDirty = true;
        }
    }

    key2WasDown = key2Down;
}

void handleKey3(const bool key3Down)
{
    if (key3Down && !key3WasDown) {
        if (screen == Screen::ParameterTuning) {
            adjustParam(paramIndex, +1);
            displayDirty = true;
        }
    }
    key3WasDown = key3Down;
}

void handleKey4(const bool key4Down)
{
    if (key4Down && !key4WasDown) {
        if (screen == Screen::ParameterTuning) {
            adjustParam(paramIndex, -1);
            displayDirty = true;
        }
    }
    key4WasDown = key4Down;
}

} // namespace

namespace HTaskMenu {

void init()
{
    HTaskMenuFont_Init();
    screen = Screen::TaskList;
    currentTask = TaskId::TrackLapAndStop;
    operationIndex = 0U;
    paramIndex = 0U;
    running = false;
    hasFinished = false;
    taskStartTick = xTaskGetTickCount();
    finalElapsedMs = 0U;
    key1WasDown = false;
    key2WasDown = false;
    key3WasDown = false;
    key4WasDown = false;
    key1DownTick = taskStartTick;
    key1LongHandled = false;
    displayDirty = true;
    lastDisplayTick = taskStartTick;
    renderIfNeeded(taskStartTick);
}

void process()
{
    const TickType_t now = xTaskGetTickCount();
    handleKey1(now, Key::isDown(KEY1));
    handleKey2(now, Key::isDown(KEY2));
    handleKey3(Key::isDown(KEY3));
    handleKey4(Key::isDown(KEY4));
    renderIfNeeded(now);
}

TaskId selectedTask()
{
    return currentTask;
}

bool isRunning()
{
    return running;
}

uint32_t elapsedMs()
{
    if (!running) {
        return finalElapsedMs;
    }

    return ticksToMilliseconds(xTaskGetTickCount() - taskStartTick);
}

void finishTask()
{
    if (!running) {
        return;
    }

    finalElapsedMs = elapsedMs();
    running = false;
    hasFinished = true;
    screen = Screen::Finished;
    displayDirty = true;
}

} // namespace HTaskMenu
