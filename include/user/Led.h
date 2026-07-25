#ifndef LED_H
#define LED_H

#include "Base.h"
#include "ti_msp_dl_config.h"

// LED/蜂鸣器编号。LED1/LED2 为低电平亮，BUZZER 为高电平响。
#define LED0 0
#define LED1 1
#define LED2 2
#define BUZZER 3

/*
 * LED 和蜂鸣器模块。
 * 当前硬件：LED1 PB11、LED2 PB21，低电平点亮；蜂鸣器 PB17，高电平响。
 */
class Led : public Base {
public:
    // 初始化 LED/蜂鸣器状态，通常会把 LED 熄灭、蜂鸣器关闭。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 打开指定 LED 或蜂鸣器。id 使用 LED1、LED2、BUZZER。
    static void on(uint8_t id);

    // 关闭指定 LED 或蜂鸣器。id 使用 LED1、LED2、BUZZER。
    static void off(uint8_t id);

    // 打开蜂鸣器，等价于 on(BUZZER)。
    static void buzzerOn();

    // 关闭蜂鸣器，等价于 off(BUZZER)。
    static void buzzerOff();
};

#endif // LED_H

