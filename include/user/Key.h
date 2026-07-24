#ifndef KEY_H
#define KEY_H

#include "Base.h"
#include "ti_msp_dl_config.h"

#define KEY_NONE 0
#define KEY1 1
#define KEY2 2
#define KEY3 3
#define KEY4 4

class Key : public Base {
public:
    static void init();
    static void inject();

    static uint8_t get();
    static bool isDown(uint8_t id);
};

#endif //KEY_H