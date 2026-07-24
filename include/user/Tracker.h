#ifndef TRACKER_H
#define TRACKER_H

#include "Base.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

#define TRACKER_SENSOR_COUNT 8

class Tracker : public Base {
public:
    static void init();
    static void inject();

    // Bit0 is the leftmost sensor. A bit value of 1 means black line detected.
    static uint8_t readRaw();
    static void getRawString(char out[9]);
    static uint8_t isBlack(uint8_t index);
    static float getError();
    static float getDiff();
    static void setDiffLimit(float limit);
    static void reset();
};

#endif //TRACKER_H