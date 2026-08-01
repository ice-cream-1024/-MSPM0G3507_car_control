#ifndef TISMARTCAR_H_TASK_MENU_H
#define TISMARTCAR_H_TASK_MENU_H

#include <cstdint>

/*
 * 2026 年 H 题任务菜单。
 *
 * 该模块只负责：
 * 1. OLED 菜单显示；
 * 2. KEY1 短按/长按和 KEY2 确认事件；
 * 3. 记录任务开始到结束的时间。
 *
 * 当前模块不会自动创建 FreeRTOS 任务，也没有接入 main.cpp。
 * 后续在任务中周期调用 process() 即可启用菜单。
 */
namespace HTaskMenu {

enum class TaskId : uint8_t {
    TrackLapAndStop = 2,   // H 题第 2 项：循迹一圈并停车
    BallPlusMinusFive = 3, // H 题第 3 项：摆球运行到 +5cm 和 -5cm
    AToBCenter = 4,        // H 题第 4 项：A 到 B，钢球保持在中心
    LapCenter = 5,         // H 题第 5 项：一圈中心保持
    LapAnyPosition = 6,    // H 题第 6 项：一圈任意位置保持
    ParameterTuning = 7    // 菜单 7：参数调节（L/R距离/KP1/KP3）
};

// 初始化菜单状态并刷新一次 OLED。OLED 必须已经由 Oled::init() 初始化。
void init();

// 周期调用一次，建议周期为 10ms。内部不阻塞，不创建任务。
void process();

// 获取当前选中的 H 题任务编号，返回 2~6。
TaskId selectedTask();

// 判断当前是否已经按 KEY2 开始任务。
bool isRunning();

// 获取当前任务已运行时间，单位：毫秒。
uint32_t elapsedMs();

// 外部控制逻辑完成任务时调用，OLED 将显示最终耗时。
// 菜单独立测试时，任务运行期间再次按 KEY2 也会调用该接口。
void finishTask();

} // namespace HTaskMenu

#endif // TISMARTCAR_H_TASK_MENU_H
