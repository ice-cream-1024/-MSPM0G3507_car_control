#ifndef TISMARTCAR_BLUETOOTH_H
#define TISMARTCAR_BLUETOOTH_H

#include "Base.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

#define BLUETOOTH_RX_BUFFER_SIZE 128

class Bluetooth : public Base {
public:
    static void init();
    static void inject();

    // 串口发送字符串，例如 Bluetooth::send("run\r\n");
    static void send(const char *str);

    // 串口发送指定长度的数据。
    static void send(const uint8_t *data, uint16_t len);

    // 在任务循环里反复调用：接收串口字节，拼出 [xxx] 数据包，然后调用 processPacket()。
    static void process();

    // 解析完整数据包。收到 [key,1,up] 时，传进来的 packet 是 "key,1,up"。
    static void processPacket(char *packet);
};

#endif // TISMARTCAR_BLUETOOTH_H