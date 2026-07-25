#ifndef TISMARTCAR_ULTRASONIC_H
#define TISMARTCAR_ULTRASONIC_H

#include <stdint.h>

#include "Base.h"
#include "ti_msp_dl_config.h"

/**
 * @brief 超声波测距模块封装。
 *
 * 当前工程的接线约定：
 *   - TRIG -> PB10，单片机输出触发脉冲。
 *   - ECHO -> PB14，单片机读取回波高电平宽度。
 *
 * 使用方式：周期性调用 Ultrasonic::measure() 触发一次测距，然后通过
 * distanceCm() / distanceMm() 读取最近一次结果。测距失败或超时时，isValid()
 * 会返回 false。
 *
 * 注意：常见 HC-SR04 的 ECHO 可能输出 5V，而 MSPM0 GPIO 只能承受 3.3V
 * 逻辑电平。若模块 ECHO 是 5V，请先通过电阻分压或电平转换后再接 PB14。
 */
class Ultrasonic : public Base {
public:
    enum class Status : uint8_t {
        Idle = 0,        // 还没有开始测量。
        Ok,              // 最近一次测量成功。
        EchoLowTimeout,  // 等待 ECHO 变高超时，常见于 ECHO 没接对、模块没供电、TRIG 没触发。
        EchoHighTimeout  // ECHO 一直保持高电平，常见于接线异常或模块异常。
    };

    /**
     * @brief 初始化超声波模块的软件状态。
     *
     * GPIO 的方向和复用由 SYSCFG_DL_init() 根据 SysConfig 自动完成。这个函数
     * 只负责清空上一次测量数据，并把 TRIG 拉低。
     */
    static void init();

    /**
     * @brief 预留接口，保持与项目中其他模块相同的类结构。
     *
     * 当前函数不执行任何操作。
     */
    static void inject();

    /**
     * @brief 触发一次超声波测距。
     *
     * 函数会产生约 10us 的 TRIG 高电平，然后等待 ECHO 高电平并计算持续时间。
     * 内部带超时保护，不会无限卡死。返回 true 表示测量成功，返回 false 表示
     * 未收到回波或等待超时。
     */
    static bool measure();

    /**
     * @brief 获取最近一次有效测量的距离，单位 cm。
     *
     * 如果最近一次测量无效，返回上一次保存的数值；调用前建议先判断 isValid()。
     */
    static float distanceCm();

    /**
     * @brief 获取最近一次有效测量的距离，单位 mm。
     *
     * 如果最近一次测量无效，返回上一次保存的数值；调用前建议先判断 isValid()。
     */
    static float distanceMm();

    /**
     * @brief 获取最近一次测量的 ECHO 高电平持续时间，单位 us。
     *
     * 这个值适合调试。如果距离异常，可以先看 echoTimeUs() 是否随障碍物距离变化。
     */
    static uint32_t echoTimeUs();

    /**
     * @brief 判断最近一次测量结果是否有效。
     *
     * true 表示收到完整 ECHO 脉冲；false 表示等待上升沿、下降沿或脉宽测量超时。
     */
    static bool isValid();

    /**
     * @brief 获取最近一次测量状态，用于 OLED/串口诊断失败原因。
     */
    static Status status();

    /**
     * @brief 直接读取当前 ECHO 引脚电平。1 表示 PB14 当前为高，0 表示当前为低。
     */
    static uint8_t echoLevel();

    /**
     * @brief 获取状态短字符串：OK / LOW / HIGH / IDLE。
     */
    static const char *statusText();

    /**
     * @brief 通过板载 Type-C 串口发送最近一次测距结果。
     *
     * 输出示例：
     *   ultrasonic:23.45cm,echo:1360us
     */
    static void sendDebug();
};

#endif // TISMARTCAR_ULTRASONIC_H
