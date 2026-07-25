#ifndef TRACKER_H
#define TRACKER_H

#include "Base.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

// 八路循迹传感器数量。
#define TRACKER_SENSOR_COUNT 8

/*
 * 八路循迹模块。
 * 当前硬件从左到右：A24、B25、B24、B20、A14、B18、B19、A30。
 * 当前约定：高电平表示检测到黑线；readRaw() 的 bit0 表示最左侧传感器。
 */
class Tracker : public Base {
public:
    // 初始化循迹模块软件状态，清零上一次有效误差和循迹 PID 状态。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 读取八路循迹原始状态。bit0 为最左侧，bit7 为最右侧；1 表示黑线。
    static uint8_t readRaw();

    // 把 readRaw() 结果转成 8 字符字符串，例如 "00011000"，方便串口/OLED 调试顺序。
    static void getRawString(char out[9]);

    // 判断指定通道是否检测到黑线。index 范围 0~7，0 表示最左侧。
    static uint8_t isBlack(uint8_t index);

    // 计算循迹加权误差。没有任何传感器检测到黑线时，返回上一次有效误差。
    static float getError();

    // 用 TurnErrorPid 计算循迹差速 diff。当前不做 diff 限幅，直接返回 PID 原始输出。
    static float getDiff();

    // 清零循迹上一次有效误差，并复位 TurnErrorPid。
    static void reset();
};

#endif // TRACKER_H
