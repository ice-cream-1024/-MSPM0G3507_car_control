#ifndef TRACKER_H
#define TRACKER_H

#include "Base.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

// 八路循迹传感器数量。
#define TRACKER_SENSOR_COUNT 8

/*
 * 八路循迹模块。
 * 当前约定：高电平表示检测到黑线。
 *
 * 软件对外统一使用“实际物理从左到右”的顺序：
 *   index 0 = 实际最左边第1颗
 *   index 7 = 实际最右边第8颗
 *
 * 你当前实测接线和 Track1~Track8 是反向的，所以 Tracker.cpp 里用
 * TRACKER_PHYSICAL_ORDER 做了映射修正。上层不要再关心真实线接到了哪个 Track 通道。
 */
class Tracker : public Base {
public:
    // 初始化循迹模块软件状态，清零上一次有效误差和循迹 PID 状态。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 读取八路循迹原始状态。bit0 为实际最左侧，bit7 为实际最右侧；1 表示黑线。
    static uint8_t readRaw();

    // 读取停车识别使用的逻辑黑线状态（T2.2.0 停车逻辑依赖，保留取反）。
    static uint8_t
    readBlackRaw();

    // 把 readRaw() 结果转成 8 字符字符串。
    // 例：实际第1颗检测到黑线 -> "10000000"；实际第8颗检测到黑线 -> "00000001"。
    static void getRawString(char out[9]);

    // 判断指定物理位置是否检测到黑线。index 范围 0~7，0 表示实际最左侧。
    static uint8_t isBlack(uint8_t index);

    // 计算循迹加权误差。没有任何传感器检测到黑线时，返回上一次有效误差。
    static float getError();

    // 按任务选择循迹加权误差：trackPidId=1 使用 T2 权重，其他值使用 T4 权重。
    static float getError(uint8_t trackPidId);

    // 用 TurnErrorPid 计算循迹差速 diff。当前不做 diff 限幅，直接返回 PID 原始输出。
    static float getDiff();

    // 按任务选择循迹差速：trackPidId=1 使用 T2 权重，其他值使用 T4 权重。
    static float getDiff(uint8_t trackPidId);

    // 清零循迹上一次有效误差，并复位 TurnErrorPid。
    static void reset();
};

#endif // TRACKER_H
