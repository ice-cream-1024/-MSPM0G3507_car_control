#ifndef KEY_H
#define KEY_H

#include "Base.h"
#include "ti_msp_dl_config.h"

// 没有按键按下时返回的值。
#define KEY_NONE 0

// 四个用户按键编号。当前硬件约定：按下为高电平。
#define KEY1 1


#define KEY2 2
#define KEY3 3
#define KEY4 4

/*
 * 独立按键读取模块。
 * 这个模块只提供“当前电平是否按下”的简单读取，不做复杂事件队列。
 */
class Key : public Base {
public:
    // 初始化按键模块的软件状态。GPIO 输入由 SysConfig 生成代码配置。
    static void init();

    // 预留扩展入口，当前为空。
    static void inject();

    // 返回当前按下的第一个按键编号；没有按下返回 KEY_NONE。
    static uint8_t get();

    // 判断指定按键是否正在按下。id 使用 KEY1 ~ KEY4。
    static bool isDown(uint8_t id);
};

#endif // KEY_H
