#ifndef TISMARTCAR_TYPEC_UART_H
#define TISMARTCAR_TYPEC_UART_H

#include <stdint.h>

#include "Base.h"
#include "ti_msp_dl_config.h"

/*
 * 板载 Type-C 串口发送助手。
 * 当前使用 SysConfig 里的 PRINTF 实例，也就是 UART0：
 *   - PA10：UART0_TX，单片机发送到 CH340/电脑。
 *   - PA11：UART0_RX，电脑发送到单片机。
 * 这个类当前只封装发送，适合给 VOFA、串口助手、上位机发送调试数据。
 */
class TypeCUart : public Base {
public:
    // 初始化发送助手的软件状态。UART 硬件由 SYSCFG_DL_init() 初始化。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 发送以 '\0' 结尾的字符串，例如 TypeCUart::send("hello\r\n");。
    static void send(const char *str);

    // 发送固定长度的原始字节，适合二进制上位机协议帧。
    static void send(const uint8_t *data, uint16_t len);

    // 发送字符串并自动追加 \r\n。
    static void sendLine(const char *str);

    // 以十进制文本发送有符号整数，不依赖 printf 重定向。
    static void sendInt(int32_t value);

    // 以十进制文本发送浮点数，decimals 指定小数位数。
    static void sendFloat(float value, uint8_t decimals = 2);

    // 轮询接收一行文本，遇到回车或换行后返回 true；返回内容以 '\0' 结尾。
    static bool receiveLine(char *buffer, uint16_t capacity);

    // 轮询接收一个原始字节；收到返回 true，未收到返回 false。
    static bool receiveByte(uint8_t *byte);
};

#endif // TISMARTCAR_TYPEC_UART_H
