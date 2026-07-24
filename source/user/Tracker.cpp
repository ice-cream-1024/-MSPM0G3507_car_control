#include "../../include/user/Tracker.h"
#include "../../include/user/Pid.h"

namespace {
constexpr float TRACKER_WEIGHTS[TRACKER_SENSOR_COUNT] = {
    7.0f, 5.0f, 3.0f, 1.0f, -1.0f, -3.0f, -5.0f, -7.0f
};

float lastValidError = 0.0f;
float diffLimit = 30.0f;

float absFloat(const float value) {
    return value >= 0.0f ? value : -value;
}

float clampFloat(const float value, const float low, const float high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

#if defined(Tracker_Track1_PIN) && (defined(Tracker_Track1_PORT) || defined(Tracker_PORT))
bool readTrack1() {
#ifdef Tracker_Track1_PORT
    return DL_GPIO_readPins(Tracker_Track1_PORT, Tracker_Track1_PIN) != 0U;
#else
    return DL_GPIO_readPins(Tracker_PORT, Tracker_Track1_PIN) != 0U;
#endif
}
#else
bool readTrack1() { return false; }
#endif

#if defined(Tracker_Track2_PIN) && (defined(Tracker_Track2_PORT) || defined(Tracker_PORT))
bool readTrack2() {
#ifdef Tracker_Track2_PORT
    return DL_GPIO_readPins(Tracker_Track2_PORT, Tracker_Track2_PIN) != 0U;
#else
    return DL_GPIO_readPins(Tracker_PORT, Tracker_Track2_PIN) != 0U;
#endif
}
#else
bool readTrack2() { return false; }
#endif

#if defined(Tracker_Track3_PIN) && (defined(Tracker_Track3_PORT) || defined(Tracker_PORT))
bool readTrack3() {
#ifdef Tracker_Track3_PORT
    return DL_GPIO_readPins(Tracker_Track3_PORT, Tracker_Track3_PIN) != 0U;
#else
    return DL_GPIO_readPins(Tracker_PORT, Tracker_Track3_PIN) != 0U;
#endif
}
#else
bool readTrack3() { return false; }
#endif

#if defined(Tracker_Track4_PIN) && (defined(Tracker_Track4_PORT) || defined(Tracker_PORT))
bool readTrack4() {
#ifdef Tracker_Track4_PORT
    return DL_GPIO_readPins(Tracker_Track4_PORT, Tracker_Track4_PIN) != 0U;
#else
    return DL_GPIO_readPins(Tracker_PORT, Tracker_Track4_PIN) != 0U;
#endif
}
#else
bool readTrack4() { return false; }
#endif

#if defined(Tracker_Track5_PIN) && (defined(Tracker_Track5_PORT) || defined(Tracker_PORT))
bool readTrack5() {
#ifdef Tracker_Track5_PORT
    return DL_GPIO_readPins(Tracker_Track5_PORT, Tracker_Track5_PIN) != 0U;
#else
    return DL_GPIO_readPins(Tracker_PORT, Tracker_Track5_PIN) != 0U;
#endif
}
#else
bool readTrack5() { return false; }
#endif

#if defined(Tracker_Track6_PIN) && (defined(Tracker_Track6_PORT) || defined(Tracker_PORT))
bool readTrack6() {
#ifdef Tracker_Track6_PORT
    return DL_GPIO_readPins(Tracker_Track6_PORT, Tracker_Track6_PIN) != 0U;
#else
    return DL_GPIO_readPins(Tracker_PORT, Tracker_Track6_PIN) != 0U;
#endif
}
#else
bool readTrack6() { return false; }
#endif

#if defined(Tracker_Track7_PIN) && (defined(Tracker_Track7_PORT) || defined(Tracker_PORT))
bool readTrack7() {
#ifdef Tracker_Track7_PORT
    return DL_GPIO_readPins(Tracker_Track7_PORT, Tracker_Track7_PIN) != 0U;
#else
    return DL_GPIO_readPins(Tracker_PORT, Tracker_Track7_PIN) != 0U;
#endif
}
#else
bool readTrack7() { return false; }
#endif

#if defined(Tracker_Track8_PIN) && (defined(Tracker_Track8_PORT) || defined(Tracker_PORT))
bool readTrack8() {
#ifdef Tracker_Track8_PORT
    return DL_GPIO_readPins(Tracker_Track8_PORT, Tracker_Track8_PIN) != 0U;
#else
    return DL_GPIO_readPins(Tracker_PORT, Tracker_Track8_PIN) != 0U;
#endif
}
#else
bool readTrack8() { return false; }
#endif

bool readByIndex(const uint8_t index) {
    switch (index) {
        case 0: return readTrack1();
        case 1: return readTrack2();
        case 2: return readTrack3();
        case 3: return readTrack4();
        case 4: return readTrack5();
        case 5: return readTrack6();
        case 6: return readTrack7();
        case 7: return readTrack8();
        default: return false;
    }
}
} // namespace

void Tracker::init() {
    reset();
}

void Tracker::inject() {}

uint8_t Tracker::readRaw() {
    uint8_t raw = 0;

    for (uint8_t i = 0; i < TRACKER_SENSOR_COUNT; ++i) {
        if (readByIndex(i)) {
            raw |= static_cast<uint8_t>(1U << i);
        }
    }

    return raw;
}


void Tracker::getRawString(char out[9]) {
    const uint8_t raw = readRaw();

    for (uint8_t i = 0; i < TRACKER_SENSOR_COUNT; ++i) {
        out[i] = ((raw & static_cast<uint8_t>(1U << i)) != 0U) ? '1' : '0';
    }
    out[TRACKER_SENSOR_COUNT] = '\0';
}
uint8_t Tracker::isBlack(const uint8_t index) {
    if (index >= TRACKER_SENSOR_COUNT) {
        return 0;
    }
    return readByIndex(index) ? 1U : 0U;
}

float Tracker::getError() {
    const uint8_t raw = readRaw();
    float weightedSum = 0.0f;
    float activeCount = 0.0f;

    for (uint8_t i = 0; i < TRACKER_SENSOR_COUNT; ++i) {
        if ((raw & static_cast<uint8_t>(1U << i)) != 0U) {
            weightedSum += TRACKER_WEIGHTS[i];
            activeCount += 1.0f;
        }
    }

    if (activeCount == 0.0f) {
        return lastValidError;
    }

    lastValidError = weightedSum / activeCount;
    return lastValidError;
}

float Tracker::getDiff() {
    const float error = getError();
    PID_caculate(&TurnErrorPid, error, 0.0);
    return clampFloat(static_cast<float>(TurnErrorPid.output), -diffLimit, diffLimit);
}

void Tracker::setDiffLimit(const float limit) {
    diffLimit = absFloat(limit);
}

void Tracker::reset() {
    lastValidError = 0.0f;
    PID_Reset(&TurnErrorPid);
}