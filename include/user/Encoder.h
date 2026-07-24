#ifndef ENCODER_H
#define ENCODER_H

#include "Base.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

class Encoder : public Base {
public:
    static void init();
    static void inject();

    static int16_t getLeft();
    static int16_t getRight();
    static void reset();
};

#endif //ENCODER_H