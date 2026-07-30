#ifndef TISMARTCAR_ZDT_STEPPER_H
#define TISMARTCAR_ZDT_STEPPER_H

#include <cstdint>

#include "Base.h"

enum class ZdtStepperError : uint8_t {
    None,
    Timeout,
    ParameterError,
    FrameError,
    MotorProtection,
    NotConfigured
};

struct ZdtStepperState {
    bool online;
    bool enabled;
    bool configured;
    float targetAngleDeg;
    float actualAngleDeg;
    ZdtStepperError lastError;
    uint8_t lastTxLength;
    uint8_t lastTxFrame[8];
    uint8_t lastRxLength;
    uint8_t lastRxFrame[8];
    uint8_t lastPositionTxLength;
    uint8_t lastPositionTxFrame[12];
    uint8_t lastPositionResponse;
    uint32_t frameErrorCount;
    uint32_t rxOverflowCount;
};

enum class ZdtStepperMotionMode : uint8_t {
    Normal,
    Brake,
    Return
};

/*
 * ZDT X42S 串口步进电机底层模块。
 *
 * 该模块使用 UART2 的 PB15(TX)/PB16(RX)，通过 Emm 固定 0x6B 协议控制电机。
 * 上层只传横梁目标角度，不能在 main.cpp 中直接拼接二进制协议帧。
 */
class ZdtStepper : public Base {
public:
    // 初始化软件状态并清理 UART2 接收 FIFO，不会让电机运动。
    static void init();

    // 在步进电机 FreeRTOS 任务中周期调用，处理接收、超时和最新目标发送。
    static void inject();

    // 发送电机使能或失能命令。
    static bool enable(bool enabled);

    // 将电机当前位置设置为坐标零点。只有机械上已调平时才能调用。
    static bool setCurrentPositionZero();

    // 设置快速位置模式的速度和加速度参数。
    static bool configureFastPosition(uint16_t speedRpm, uint8_t acceleration);

    // 设置横梁绝对目标角度，单位为度。只保存最新目标，不使用相对位置累加。
    static bool setAngle(float angleDeg);

    // 切换运动速度模式。只记录请求，由ZDT任务在模式变化时发送一次F1配置。
    static bool setMotionMode(ZdtStepperMotionMode mode);

    // 请求读取电机编码器实际角度。
    static bool requestActualAngle();

    // 立即停止电机运动。
    static bool stop();

    // 获取当前状态快照，用于调试和上层故障判断。
    static ZdtStepperState getState();
};

#endif // TISMARTCAR_ZDT_STEPPER_H
