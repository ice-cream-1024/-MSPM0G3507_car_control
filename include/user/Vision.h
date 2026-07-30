#ifndef TISMARTCAR_VISION_H
#define TISMARTCAR_VISION_H

#include <cstdint>

#include "Base.h"

/*
 * K230 上位机 → MSPM0 下位机 视觉数据解析模块。
 *
 * 通信链路：
 *   UART3 (HOST) — PB13=RX, PB12=TX — 115200 8N1
 *   每 50ms 接收一帧 10 字节钢球状态帧。
 *
 * 使用方法：
 *   1. 系统初始化后调用 Vision::init()
 *   2. 在 FreeRTOS 任务中 1ms 周期调用 Vision::inject()
 *   3. 上层通过 Vision::getBallState() 读取最新解析结果
 */

/* K230 帧校验错误码。 */
enum class VisionFrameError : uint8_t {
    None,
    FrameHeadMismatch     // AA 或 55 不匹配
};

/*
 * 钢球状态结构体（解析后的物理量）。
 *
 * 单位：
 *   ball_x_mm      — mm，钢球相对水管中心的水平坐标，左负右正，范围 ±125.0mm
 *   vel_mm_s       — mm/s，钢球瞬时速度，左负右正
 *   origin_mm      — mm，原点偏移，固定为 0.0（水管中心）
 *   detected       — true = K230 检测到钢球
 *   stable         — true = 钢球在 ±10mm 内持续 ≥800ms（可信任此位）
 */
struct VisionBallState {
    float ball_x_mm;
    float vel_mm_s;
    float origin_mm;
    bool detected;
    bool stable;
    uint8_t flags;
    uint8_t frameCount;          // 累计成功解析帧数
    VisionFrameError lastError;
    uint8_t lastRxFrame[10];     // 最近一帧原始字节（调试用）
};

class Vision : public Base {
public:
    /* 初始化解析器状态并清理 UART3 RX FIFO。 */
    static void init();

    /*
     * 在步进电机/视觉 FreeRTOS 任务中周期调用（建议 1ms）。
     * 消费 RX 环形缓冲中的字节，更新解析状态。
     */
    static void inject();

    /* 获取最近一次成功解析的钢球状态快照（线程安全）。 */
    static VisionBallState getBallState();

    /* 复位帧计数器和错误状态。 */
    static void resetCounters();
};

#endif // TISMARTCAR_VISION_H
