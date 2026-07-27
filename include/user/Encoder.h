#ifndef ENCODER_H
#define ENCODER_H

#include "Base.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

/*
 * 左右轮编码器模块。
 * 当前默认使用 GPIOA 中断计数：左右 A 相上升沿触发，读取 B 相判断方向。
 * getLeft(sampleMs)/getRight(sampleMs) 返回滤波后的实际速度，单位：脉冲/秒 pps。
 */
class Encoder : public Base {
public:
    // 初始化编码器软件计数，并记录当前 A/B 初始状态。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 备用轮询接口：按 A/B 四状态变化解码。当前中断计数模式下控制任务不调用它。
    static void poll();

    // 获取左轮滤波后的实际速度，单位：脉冲/秒 pps。sampleMs 必须等于本次调用距离上次调用的周期。
    static float getLeft(uint32_t sampleMs);

    // 获取右轮滤波后的实际速度，单位：脉冲/秒 pps。sampleMs 必须等于本次调用距离上次调用的周期。
    static float getRight(uint32_t sampleMs);

    // 在同一个采样窗口内读取左右原始脉冲，并计算对应的滤波速度；避免重复读取导致脉冲被清零。
    static void sampleSpeed(uint32_t sampleMs,
                            bool filterRightReverse,
                            int64_t &leftPulse,
                            int64_t &rightPulse,
                            float &rightFilteredPulse,
                            float &leftSpeed,
                            float &rightSpeed);

    // 获取本周期左编码器原始脉冲数，读取后清零；只用于调试，不做滤波、不做单位换算。
    static int64_t getLeftPulse();

    // 获取本周期右编码器原始脉冲数，读取后清零；只用于调试，不做滤波、不做单位换算。
    static int64_t getRightPulse();

    // 清零本周期左右编码器脉冲数，不清零累计脉冲。
    static void reset();

    // 获取左编码器从上次 resetTotal() 以来的累计脉冲数；不做距离换算，不做限幅。
    static int64_t getLeftTotal();

    // 获取右编码器从上次 resetTotal() 以来的累计脉冲数；不做距离换算，不做限幅。
    static int64_t getRightTotal();

    // 获取左右累计脉冲的平均值；适合粗略表示小车前进距离对应的平均脉冲。
    static int64_t getAverageTotal();

    // 读取左编码器 A 相当前电平，1 表示高电平，0 表示低电平；用于硬件接线诊断。
    static uint8_t leftALevel();

    // 读取左编码器 B 相当前电平，1 表示高电平，0 表示低电平；用于硬件接线诊断。
    static uint8_t leftBLevel();

    // 读取右编码器 A 相当前电平，1 表示高电平，0 表示低电平；用于硬件接线诊断。
    static uint8_t rightALevel();

    // 读取右编码器 B 相当前电平，1 表示高电平，0 表示低电平；用于硬件接线诊断。
    static uint8_t rightBLevel();

    // 清零左右累计脉冲；建议在开始一段距离测量前调用。
    static void resetTotal();
};

#endif // ENCODER_H
