#ifndef ENCODER_H
#define ENCODER_H

#include "Base.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

/*
 * 左右轮编码器模块。
 * 当前写法使用 A 相 GPIO 中断计数，读取 B 相判断方向。
 * getLeft()/getRight() 用作速度环的“本周期脉冲数”；Total 接口用于距离/累计脉冲调试。
 */
class Encoder : public Base {
public:
    // 初始化编码器软件计数，并打开 GPIO 中断。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 轮询编码器 A 相边沿并更新累计脉冲。
    // 当前测试阶段使用这个接口排查硬件跳变，不依赖 GPIO 中断。
    static void poll();

    // 获取本周期左编码器脉冲数，读取后清零；返回 int64_t，不做限幅。
    static int64_t getLeft();

    // 获取本周期右编码器脉冲数，读取后清零；返回 int64_t，不做限幅。
    static int64_t getRight();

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


