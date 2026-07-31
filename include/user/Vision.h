#ifndef TISMARTCAR_VISION_H
#define TISMARTCAR_VISION_H

#include <cstdint>

#include "Base.h"

/* K230通过UART3持续发送的10字节钢球状态帧解析模块。 */
enum class VisionFrameError : uint8_t {
    None,
    FrameHeadMismatch,
    FrameTailMismatch
};

/* 解析后的钢球状态，长度和速度统一使用mm单位。 */
struct VisionBallState {
    float ballXMm;
    float velocityMmPerS;
    float originMm;
    bool detected;
    bool stable;
    uint8_t flags;
    uint32_t frameCount;
    uint32_t errorCount;
    uint32_t rxOverflowCount;
    uint32_t rxByteCount;
    uint32_t lastFrameAgeMs;
    VisionFrameError lastError;
    uint8_t lastRxFrame[10];
};

class Vision : public Base {
public:
    /* 初始化UART3接收中断、环形缓冲和解析器，不发送握手数据。 */
    static void init();

    /* 在FreeRTOS任务中周期调用，建议1ms一次。 */
    static void inject();

    /* 获取最近一次成功解析的钢球状态。 */
    static VisionBallState getBallState();

    /* 按接收顺序取出一帧，供VOFA逐帧输出；没有新帧时返回false。 */
    static bool pollBallState(VisionBallState *state);

    /* 清零帧计数和解析错误计数。 */
    static void resetCounters();
};

#endif // TISMARTCAR_VISION_H
