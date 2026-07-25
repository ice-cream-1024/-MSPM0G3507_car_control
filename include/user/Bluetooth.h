#ifndef TISMARTCAR_BLUETOOTH_H
#define TISMARTCAR_BLUETOOTH_H

#include "Base.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

// 蓝牙接收缓冲区长度。包太长会被丢弃，等待下一个 '[' 重新开始。
#define BLUETOOTH_RX_BUFFER_SIZE 128

/*
 * 蓝牙串口模块。
 * 当前硬件：PB6 为单片机 TX，接蓝牙 RX；PB7 为单片机 RX，接蓝牙 TX。
 * 当前协议：只接收形如 [xxx] 的完整包，收到后先原样回传，再解析内容。
 */
class Bluetooth : public Base {
public:
    // 初始化蓝牙接收状态，并清掉 UART FIFO 中可能残留的数据。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 发送以 '\0' 结尾的字符串，例如 Bluetooth::send("[key,1,up]\r\n");。
    static void send(const char *str);

    // 发送指定长度的原始字节，适合二进制数据或非 '\0' 结尾的数据。
    static void send(const uint8_t *data, uint16_t len);

    // 发送单通道绘图数据包，格式：[plot,value]。例如 Bluetooth::sendPlot(50);
    static void sendPlot(float value);

    // 发送双通道绘图数据包，格式：[plot,value1,value2]。例如 Bluetooth::sendPlot(70, 90);
    static void sendPlot(float value1, float value2);

    // 发送三通道绘图数据包，适合 yaw/pitch/roll 或左速/右速/diff 这类三条曲线。
    static void sendPlot(float value1, float value2, float value3);

    // 发送多通道绘图数据包，values 指向数据数组，count 是数组元素个数。
    // 例如 float data[4] = {a, b, c, d}; Bluetooth::sendPlot(data, 4);
    static void sendPlot(const float *values, uint8_t count);

    // 非阻塞接收处理函数。建议在 FreeRTOS 蓝牙任务里周期性调用。
    // 它会从 UART FIFO 取字节，拼出 [key,...] / [slider,...] / [joystick,...] 包。
    static void process();

    // 解析完整包。传入内容不带外层中括号，例如收到 [slider,1,12.3] 时 packet 是 "slider,1,12.3"。
    // 当前行为：先原样回传完整包；key 包不保存数据；slider/joystick 数值保存到 TuningConfig.h 的 Tuning 变量中。
    static void processPacket(char *packet);
};


#endif // TISMARTCAR_BLUETOOTH_H


