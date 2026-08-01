#include "../../include/user/Tracker.h"
#include "../../include/user/Pid.h"
#include "../../include/user/TuningConfig.h"

namespace {
constexpr float TRACKER_T4_WEIGHTS[TRACKER_SENSOR_COUNT] = {
    TRACKER_WEIGHT_1, TRACKER_WEIGHT_2, TRACKER_WEIGHT_3, TRACKER_WEIGHT_4,
    TRACKER_WEIGHT_5, TRACKER_WEIGHT_6, TRACKER_WEIGHT_7, TRACKER_WEIGHT_8
};

constexpr float TRACKER_T2_WEIGHTS[TRACKER_SENSOR_COUNT] = {
    H_TRACK_T2_WEIGHT_1, H_TRACK_T2_WEIGHT_2, H_TRACK_T2_WEIGHT_3, H_TRACK_T2_WEIGHT_4,
    H_TRACK_T2_WEIGHT_5, H_TRACK_T2_WEIGHT_6, H_TRACK_T2_WEIGHT_7, H_TRACK_T2_WEIGHT_8
};

constexpr float TRACKER_T3_WEIGHTS[TRACKER_SENSOR_COUNT] = {
    H_TRACK_T3_WEIGHT_1, H_TRACK_T3_WEIGHT_2, H_TRACK_T3_WEIGHT_3, H_TRACK_T3_WEIGHT_4,
    H_TRACK_T3_WEIGHT_5, H_TRACK_T3_WEIGHT_6, H_TRACK_T3_WEIGHT_7, H_TRACK_T3_WEIGHT_8
};

// 物理从左到右对应的 Track 通道。
// 你的实测结果是：实际第1颗显示在最右位，实际第8颗显示在最左位，并且第5、第6颗实测互换，所以这里用映射表修正。
// 数字含义：0=Track1，1=Track2，...，7=Track8。
constexpr uint8_t TRACKER_PHYSICAL_ORDER[TRACKER_SENSOR_COUNT] = {
    7, 6, 5, 4, 2, 3, 1, 0
};

float lastValidErrorT2 = 0.0f;
float lastValidErrorT4 = 0.0f;
float lastValidErrorT3 = 0.0f;

const float *weightsForTask(const uint8_t trackPidId) {
    if (trackPidId == 1U) { return TRACKER_T2_WEIGHTS; }
    if (trackPidId == 3U) { return TRACKER_T3_WEIGHTS; }
    return TRACKER_T4_WEIGHTS;
}

float &lastErrorForTask(const uint8_t trackPidId) {
    if (trackPidId == 1U) { return lastValidErrorT2; }
    if (trackPidId == 3U) { return lastValidErrorT3; }
    return lastValidErrorT4;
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

bool readByPhysicalIndex(const uint8_t physicalIndex) {
    if (physicalIndex >= TRACKER_SENSOR_COUNT) {
        return false;
    }

    return readByIndex(TRACKER_PHYSICAL_ORDER[physicalIndex]);
}
} // namespace

void Tracker::init() {
    reset();
}

void Tracker::inject() {}

uint8_t Tracker::readRaw() {
    uint8_t raw = 0;

    for (uint8_t i = 0; i < TRACKER_SENSOR_COUNT; ++i) {
        if (readByPhysicalIndex(i)) {
            raw |= static_cast<uint8_t>(1U << i);
        }
    }

    return raw;
}

uint8_t Tracker::readBlackRaw() {
    return readRaw();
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
    return readByPhysicalIndex(index) ? 1U : 0U;
}

float Tracker::getError() {
    return getError(2U);
}

float Tracker::getError(const uint8_t trackPidId) {
    const uint8_t raw = readRaw();
    const float *weights = weightsForTask(trackPidId);
    float &lastValidError = lastErrorForTask(trackPidId);
    float weightedSum = 0.0f;
    float activeCount = 0.0f;

    for (uint8_t i = 0; i < TRACKER_SENSOR_COUNT; ++i) {
        if ((raw & static_cast<uint8_t>(1U << i)) != 0U) {
            weightedSum += weights[i];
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
    return getDiff(2U);
}

float Tracker::getDiff(const uint8_t trackPidId) {
    const float error = getError(trackPidId);
    PID_caculate(&TurnErrorPid, error, 0.0);
    const float diff = static_cast<float>(TurnErrorPid.output);
    Tuning::trackerError = error;
    Tuning::trackerDiff = diff;
    return diff;
}

void Tracker::reset() {
    lastValidErrorT2 = 0.0f;
    lastValidErrorT4 = 0.0f;
    lastValidErrorT3 = 0.0f;
    PID_Reset(&TurnErrorPid);
}

