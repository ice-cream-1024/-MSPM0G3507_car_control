#include "../../include/user/Key.h"

void Key::init() {}

void Key::inject() {}

uint8_t Key::get() {
    if (isDown(KEY1)) {
        return KEY1;
    }
    if (isDown(KEY2)) {
        return KEY2;
    }
    if (isDown(KEY3)) {
        return KEY3;
    }
    if (isDown(KEY4)) {
        return KEY4;
    }
    return KEY_NONE;
}

bool Key::isDown(const uint8_t id) {
    switch (id) {
        case KEY1:
            return (DL_GPIO_readPins(Key_Key1_PORT, Key_Key1_PIN) != 0);
        case KEY2:
            return (DL_GPIO_readPins(Key_Key2_PORT, Key_Key2_PIN) != 0);
        case KEY3:
            return (DL_GPIO_readPins(Key_Key3_PORT, Key_Key3_PIN) != 0);
        case KEY4:
            return (DL_GPIO_readPins(Key_Key4_PORT, Key_Key4_PIN) != 0);
        default:
            return false;
    }
}