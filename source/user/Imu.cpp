#include "Imu.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>

#include "FreeRTOS.h"
#include "Led.h"
#include "task.h"
#include "ti_msp_dl_config.h"
#include "icm45686/icm45686_port.h"

namespace {
constexpr float PI = 3.14159265358979323846f;
constexpr float RAD_TO_DEG = 180.0f / PI;
constexpr float DEG_TO_RAD = PI / 180.0f;
constexpr float IMU_UPDATE_DT_SEC = 0.005f;
constexpr uint16_t GYRO_CALIBRATION_SAMPLES = 500;
constexpr TickType_t GYRO_CALIBRATION_PERIOD_TICKS = pdMS_TO_TICKS(5);
constexpr uint16_t LED_TOGGLE_SAMPLES = 20;
constexpr float MAHONY_TWO_KP = 1.0f;
constexpr float MAHONY_TWO_KI = 0.0f;

// 根据 90°/180° 正反转测试结果，对 Z 轴角速度做比例校正。
// 校正前测得角度约偏大 1.5%，因此使用 0.985 作为当前基线。
constexpr float GYRO_Z_SCALE = 0.985f;

// 静止零偏跟踪参数：只用于抑制 Yaw 的温漂和残余零偏。
constexpr float STATIC_GYRO_THRESHOLD_DPS = 0.12f;
constexpr float STATIC_ACCEL_NORM_TOLERANCE_G = 0.08f;
constexpr TickType_t STATIC_CONFIRM_TIME_TICKS = pdMS_TO_TICKS(500);
constexpr float STATIC_BIAS_TRACK_ALPHA = 0.001f;

float accelMg[3] = {0.0f, 0.0f, 0.0f};
float rawGyroDps[3] = {0.0f, 0.0f, 0.0f};
float gyroDps[3] = {0.0f, 0.0f, 0.0f};
float gyroOffsetDps[3] = {0.0f, 0.0f, 0.0f};
float tempDegC = 0.0f;
uint16_t gyroCalibrationValidSamples = 0U;

float q0 = 1.0f;
float q1 = 0.0f;
float q2 = 0.0f;
float q3 = 0.0f;
float integralFBx = 0.0f;
float integralFBy = 0.0f;
float integralFBz = 0.0f;

float rawYawDeg = 0.0f;
float pitchDeg = 0.0f;
float rollDeg = 0.0f;
float yawZeroDeg = 0.0f;
TickType_t lastUpdateTick = 0U;
bool updateTickValid = false;
TickType_t staticSinceTick = 0U;
bool staticCandidate = false;
bool initOk = false;

float invSqrt(float x)
{
    return 1.0f / std::sqrt(x);
}

float normalizeAngle(float angle)
{
    while (angle > 180.0f) {
        angle -= 360.0f;
    }
    while (angle < -180.0f) {
        angle += 360.0f;
    }
    return angle;
}

float clampFloat(float value, float low, float high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

void resetFusion()
{
    q0 = 1.0f;
    q1 = 0.0f;
    q2 = 0.0f;
    q3 = 0.0f;
    integralFBx = 0.0f;
    integralFBy = 0.0f;
    integralFBz = 0.0f;
    rawYawDeg = 0.0f;
    pitchDeg = 0.0f;
    rollDeg = 0.0f;
    yawZeroDeg = 0.0f;
    lastUpdateTick = 0U;
    updateTickValid = false;
    staticSinceTick = 0U;
    staticCandidate = false;
}

void trackStaticZBias(const TickType_t sampleTick)
{
    const float axG = accelMg[0] / 1000.0f;
    const float ayG = accelMg[1] / 1000.0f;
    const float azG = accelMg[2] / 1000.0f;
    const float accelNormG = std::sqrt(axG * axG + ayG * ayG + azG * azG);

    const float correctedGx = rawGyroDps[0] - gyroOffsetDps[0];
    const float correctedGy = rawGyroDps[1] - gyroOffsetDps[1];
    const float correctedGz = rawGyroDps[2] - gyroOffsetDps[2];
    const float gyroNormDps = std::sqrt(correctedGx * correctedGx +
                                        correctedGy * correctedGy +
                                        correctedGz * correctedGz);

    const bool isStatic = (gyroNormDps <= STATIC_GYRO_THRESHOLD_DPS) &&
                          (std::fabs(accelNormG - 1.0f) <= STATIC_ACCEL_NORM_TOLERANCE_G);
    if (!isStatic) {
        staticCandidate = false;
        staticSinceTick = sampleTick;
        return;
    }

    if (!staticCandidate) {
        staticCandidate = true;
        staticSinceTick = sampleTick;
        return;
    }

    if ((sampleTick - staticSinceTick) < STATIC_CONFIRM_TIME_TICKS) {
        return;
    }

    // 只跟踪 Z 轴零偏，避免静止时修改 Roll/Pitch 的解算基准。
    gyroOffsetDps[2] += STATIC_BIAS_TRACK_ALPHA *
                        (rawGyroDps[2] - gyroOffsetDps[2]);
}

float getUpdateDtSec(const TickType_t sampleTick)
{
    if (!updateTickValid) {
        lastUpdateTick = sampleTick;
        updateTickValid = true;
        return IMU_UPDATE_DT_SEC;
    }

    const TickType_t elapsedTicks = sampleTick - lastUpdateTick;
    lastUpdateTick = sampleTick;

    if (elapsedTicks == 0U) {
        return IMU_UPDATE_DT_SEC;
    }

    return (static_cast<float>(elapsedTicks) * static_cast<float>(portTICK_PERIOD_MS)) / 1000.0f;
}

void mahonyUpdate(float gxRad, float gyRad, float gzRad, float axG, float ayG, float azG, float dt)
{
    if (!((axG == 0.0f) && (ayG == 0.0f) && (azG == 0.0f))) {
        float recipNorm = invSqrt(axG * axG + ayG * ayG + azG * azG);
        axG *= recipNorm;
        ayG *= recipNorm;
        azG *= recipNorm;

        float halfvx = q1 * q3 - q0 * q2;
        float halfvy = q0 * q1 + q2 * q3;
        float halfvz = q0 * q0 - 0.5f + q3 * q3;

        float halfex = ayG * halfvz - azG * halfvy;
        float halfey = azG * halfvx - axG * halfvz;
        float halfez = axG * halfvy - ayG * halfvx;

        if (MAHONY_TWO_KI > 0.0f) {
            integralFBx += MAHONY_TWO_KI * halfex * dt;
            integralFBy += MAHONY_TWO_KI * halfey * dt;
            integralFBz += MAHONY_TWO_KI * halfez * dt;
            gxRad += integralFBx;
            gyRad += integralFBy;
            gzRad += integralFBz;
        } else {
            integralFBx = 0.0f;
            integralFBy = 0.0f;
            integralFBz = 0.0f;
        }

        gxRad += MAHONY_TWO_KP * halfex;
        gyRad += MAHONY_TWO_KP * halfey;
        gzRad += MAHONY_TWO_KP * halfez;
    }

    gxRad *= 0.5f * dt;
    gyRad *= 0.5f * dt;
    gzRad *= 0.5f * dt;

    float qa = q0;
    float qb = q1;
    float qc = q2;

    q0 += (-qb * gxRad - qc * gyRad - q3 * gzRad);
    q1 += (qa * gxRad + qc * gzRad - q3 * gyRad);
    q2 += (qa * gyRad - qb * gzRad + q3 * gxRad);
    q3 += (qa * gzRad + qb * gyRad - qc * gxRad);

    float recipNorm = invSqrt(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    q0 *= recipNorm;
    q1 *= recipNorm;
    q2 *= recipNorm;
    q3 *= recipNorm;
}

void updateEulerAngles()
{
    rollDeg = std::atan2(2.0f * (q0 * q1 + q2 * q3),
                         1.0f - 2.0f * (q1 * q1 + q2 * q2)) * RAD_TO_DEG;

    float pitchSin = 2.0f * (q0 * q2 - q3 * q1);
    pitchDeg = std::asin(clampFloat(pitchSin, -1.0f, 1.0f)) * RAD_TO_DEG;

    rawYawDeg = std::atan2(2.0f * (q0 * q3 + q1 * q2),
                           1.0f - 2.0f * (q2 * q2 + q3 * q3)) * RAD_TO_DEG;
    rawYawDeg = normalizeAngle(rawYawDeg);
}

void uartSend(const uint8_t *data, uint16_t len)
{
    if (data == nullptr) {
        return;
    }

    for (uint16_t i = 0; i < len; ++i) {
        DL_UART_transmitDataBlocking(PRINTF_INST, data[i]);
    }
}

void uartSendText(const char *text)
{
    if (text == nullptr) {
        return;
    }

    uartSend(reinterpret_cast<const uint8_t *>(text), static_cast<uint16_t>(std::strlen(text)));
}

void appendFixed2(char *buffer, uint16_t bufferSize, uint16_t &offset, const char *name, float value)
{
    int32_t scaled = static_cast<int32_t>(value * 100.0f + (value >= 0.0f ? 0.5f : -0.5f));
    char sign = '\0';

    if (scaled < 0) {
        sign = '-';
        scaled = -scaled;
    }

    int32_t integer = scaled / 100;
    int32_t fraction = scaled % 100;

    int written;
    if (sign == '-') {
        written = std::snprintf(&buffer[offset], bufferSize - offset, "%s:-%ld.%02ld", name,
                                static_cast<long>(integer), static_cast<long>(fraction));
    } else {
        written = std::snprintf(&buffer[offset], bufferSize - offset, "%s:%ld.%02ld", name,
                                static_cast<long>(integer), static_cast<long>(fraction));
    }

    if (written > 0) {
        offset = static_cast<uint16_t>(offset + written);
        if (offset >= bufferSize) {
            offset = static_cast<uint16_t>(bufferSize - 1U);
        }
    }
}

void sendCalibrationVector(const char *label, const float values[3])
{
    char buffer[128];
    uint16_t offset = 0U;

    std::snprintf(buffer, sizeof(buffer), "%s", label);
    offset = static_cast<uint16_t>(std::strlen(buffer));
    appendFixed2(buffer, sizeof(buffer), offset, "gx", values[0]);
    appendFixed2(buffer, sizeof(buffer), offset, ",gy", values[1]);
    appendFixed2(buffer, sizeof(buffer), offset, ",gz", values[2]);
    uartSendText(buffer);
    uartSendText("\r\n");
}
}

void Imu::init()
{
    resetFusion();
    rawGyroDps[0] = 0.0f;
    rawGyroDps[1] = 0.0f;
    rawGyroDps[2] = 0.0f;
    gyroDps[0] = 0.0f;
    gyroDps[1] = 0.0f;
    gyroDps[2] = 0.0f;
    gyroOffsetDps[0] = 0.0f;
    gyroOffsetDps[1] = 0.0f;
    gyroOffsetDps[2] = 0.0f;
    gyroCalibrationValidSamples = 0U;
    initOk = (icm45686_setup(1, 1, 1) == 0);
}

bool Imu::isReady()
{
    return initOk;
}

void Imu::inject()
{
}

void Imu::calibrateGyro()
{
    float gyroSum[3] = {0.0f, 0.0f, 0.0f};
    uint16_t validSamples = 0;

    for (uint16_t i = 0; i < GYRO_CALIBRATION_SAMPLES; ++i) {
        float localAccel[3];
        float localGyro[3];
        float localTemp;

        if (icm45686_read_data(localAccel, localGyro, &localTemp) == 0) {
            gyroSum[0] += localGyro[0];
            gyroSum[1] += localGyro[1];
            gyroSum[2] += localGyro[2];
            ++validSamples;
        }

        vTaskDelay(GYRO_CALIBRATION_PERIOD_TICKS);
    }

    if (validSamples > 0U) {
        gyroOffsetDps[0] = gyroSum[0] / static_cast<float>(validSamples);
        gyroOffsetDps[1] = gyroSum[1] / static_cast<float>(validSamples);
        gyroOffsetDps[2] = gyroSum[2] / static_cast<float>(validSamples);
    }
    gyroCalibrationValidSamples = validSamples;

    resetFusion();
}

void Imu::calibrateGyroWithLed(uint8_t ledId)
{
    float gyroSum[3] = {0.0f, 0.0f, 0.0f};
    float firstSample[3] = {0.0f, 0.0f, 0.0f};
    float middleSample[3] = {0.0f, 0.0f, 0.0f};
    float lastSample[3] = {0.0f, 0.0f, 0.0f};
    float minimumSample[3] = {0.0f, 0.0f, 0.0f};
    float maximumSample[3] = {0.0f, 0.0f, 0.0f};
    uint16_t validSamples = 0;
    bool ledOn = false;

    for (uint16_t i = 0; i < GYRO_CALIBRATION_SAMPLES; ++i) {
        float localAccel[3];
        float localGyro[3];
        float localTemp;

        if ((i % LED_TOGGLE_SAMPLES) == 0U) {
            ledOn = !ledOn;
            if (ledOn) {
                Led::on(ledId);
            } else {
                Led::off(ledId);
            }
        }

        if (icm45686_read_data(localAccel, localGyro, &localTemp) == 0) {
            if (validSamples == 0U) {
                firstSample[0] = localGyro[0];
                firstSample[1] = localGyro[1];
                firstSample[2] = localGyro[2];
                minimumSample[0] = localGyro[0];
                minimumSample[1] = localGyro[1];
                minimumSample[2] = localGyro[2];
                maximumSample[0] = localGyro[0];
                maximumSample[1] = localGyro[1];
                maximumSample[2] = localGyro[2];
            }

            if (validSamples == (GYRO_CALIBRATION_SAMPLES / 2U)) {
                middleSample[0] = localGyro[0];
                middleSample[1] = localGyro[1];
                middleSample[2] = localGyro[2];
            }

            lastSample[0] = localGyro[0];
            lastSample[1] = localGyro[1];
            lastSample[2] = localGyro[2];

            for (uint8_t axis = 0U; axis < 3U; ++axis) {
                if (localGyro[axis] < minimumSample[axis]) {
                    minimumSample[axis] = localGyro[axis];
                }
                if (localGyro[axis] > maximumSample[axis]) {
                    maximumSample[axis] = localGyro[axis];
                }
            }

            gyroSum[0] += localGyro[0];
            gyroSum[1] += localGyro[1];
            gyroSum[2] += localGyro[2];
            ++validSamples;
        }

        vTaskDelay(GYRO_CALIBRATION_PERIOD_TICKS);
    }

    if (validSamples > 0U) {
        gyroOffsetDps[0] = gyroSum[0] / static_cast<float>(validSamples);
        gyroOffsetDps[1] = gyroSum[1] / static_cast<float>(validSamples);
        gyroOffsetDps[2] = gyroSum[2] / static_cast<float>(validSamples);
    }
    gyroCalibrationValidSamples = validSamples;

    Led::off(ledId);
    resetFusion();

    sendCalibrationVector("IMU_CAL_FIRST:", firstSample);
    sendCalibrationVector("IMU_CAL_MIDDLE:", middleSample);
    sendCalibrationVector("IMU_CAL_LAST:", lastSample);
    sendCalibrationVector("IMU_CAL_MIN:", minimumSample);
    sendCalibrationVector("IMU_CAL_MAX:", maximumSample);
    sendCalibrationVector("IMU_CAL_AVG:", gyroOffsetDps);
}

void Imu::resetYaw()
{
    yawZeroDeg = rawYawDeg;
}

bool Imu::update()
{
    if (!initOk) {
        return false;
    }

    const TickType_t sampleTick = xTaskGetTickCount();

    if (icm45686_read_data(accelMg, rawGyroDps, &tempDegC) != 0) {
        return false;
    }

    const float updateDtSec = getUpdateDtSec(sampleTick);

    trackStaticZBias(sampleTick);
    gyroDps[0] = rawGyroDps[0] - gyroOffsetDps[0];
    gyroDps[1] = rawGyroDps[1] - gyroOffsetDps[1];
    gyroDps[2] = (rawGyroDps[2] - gyroOffsetDps[2]) * GYRO_Z_SCALE;

    const float gxRad = gyroDps[0] * DEG_TO_RAD;
    const float gyRad = gyroDps[1] * DEG_TO_RAD;
    const float gzRad = gyroDps[2] * DEG_TO_RAD;

    const float axG = accelMg[0] / 1000.0f;
    const float ayG = accelMg[1] / 1000.0f;
    const float azG = accelMg[2] / 1000.0f;

    mahonyUpdate(gxRad, gyRad, gzRad, axG, ayG, azG, updateDtSec);
    updateEulerAngles();

    return true;
}

float Imu::yaw()
{
    return normalizeAngle(rawYawDeg - yawZeroDeg);
}

float Imu::pitch()
{
    return pitchDeg;
}

float Imu::roll()
{
    return rollDeg;
}

float Imu::ax()
{
    return accelMg[0];
}

float Imu::ay()
{
    return accelMg[1];
}

float Imu::az()
{
    return accelMg[2];
}

float Imu::gx()
{
    return gyroDps[0];
}

float Imu::gy()
{
    return gyroDps[1];
}

float Imu::gz()
{
    return gyroDps[2];
}

float Imu::temperature()
{
    return tempDegC;
}

void Imu::sendVofa()
{
    char buffer[80];
    uint16_t offset = 0;

    appendFixed2(buffer, sizeof(buffer), offset, "yaw", yaw());
    if (offset < sizeof(buffer) - 1U) {
        buffer[offset++] = ',';
    }
    appendFixed2(buffer, sizeof(buffer), offset, "roll", roll());
    if (offset < sizeof(buffer) - 1U) {
        buffer[offset++] = ',';
    }
    appendFixed2(buffer, sizeof(buffer), offset, "pitch", pitch());
    if (offset < sizeof(buffer) - 2U) {
        buffer[offset++] = '\r';
        buffer[offset++] = '\n';
    }
    buffer[offset] = '\0';

    uartSendText(buffer);
}

void Imu::sendGyroDebug()
{
    char buffer[256];
    uint16_t offset = 0;

    appendFixed2(buffer, sizeof(buffer), offset, "raw_gx", rawGyroDps[0]);
    if (offset < sizeof(buffer) - 1U) {
        buffer[offset++] = ',';
    }
    appendFixed2(buffer, sizeof(buffer), offset, "raw_gy", rawGyroDps[1]);
    if (offset < sizeof(buffer) - 1U) {
        buffer[offset++] = ',';
    }
    appendFixed2(buffer, sizeof(buffer), offset, "raw_gz", rawGyroDps[2]);

    const char *labels[] = {"offset_gx", "offset_gy", "offset_gz",
                            "corrected_gx", "corrected_gy", "corrected_gz"};
    const float values[] = {gyroOffsetDps[0], gyroOffsetDps[1], gyroOffsetDps[2],
                            gyroDps[0], gyroDps[1], gyroDps[2]};
    for (uint8_t i = 0U; i < 6U; ++i) {
        if (offset < sizeof(buffer) - 1U) {
            buffer[offset++] = ',';
        }
        appendFixed2(buffer, sizeof(buffer), offset, labels[i], values[i]);
    }

    if (offset < sizeof(buffer) - 1U) {
        const int written = std::snprintf(
            &buffer[offset], sizeof(buffer) - offset, ",valid:%u,temp:%.2f\r\n",
            static_cast<unsigned>(gyroCalibrationValidSamples), tempDegC);
        if (written > 0) {
            const uint16_t remaining = static_cast<uint16_t>(sizeof(buffer) - offset);
            offset = static_cast<uint16_t>(offset +
                (static_cast<unsigned>(written) < remaining
                     ? static_cast<unsigned>(written)
                     : static_cast<unsigned>(remaining - 1U)));
        }
    }
    buffer[offset] = '\0';

    uartSendText(buffer);
}

void Imu::sendHostFrame()
{
    uint8_t frame[56] = {0};
    int16_t accelRaw[3];
    int16_t gyroRaw[3];
    int16_t tempRaw;
    float rollValue = roll();
    float pitchValue = pitch();
    float yawValue = yaw();

    for (uint8_t i = 0; i < 3U; ++i) {
        accelRaw[i] = static_cast<int16_t>(accelMg[i] * 2.048f);
        gyroRaw[i] = static_cast<int16_t>(gyroDps[i] * 16.4f);
    }
    tempRaw = static_cast<int16_t>(tempDegC * 100.0f);

    frame[0] = 0xAA;
    frame[1] = 0x55;
    frame[2] = 0x02;
    frame[3] = 0x36;

    std::memcpy(&frame[4], accelRaw, sizeof(accelRaw));
    std::memcpy(&frame[10], gyroRaw, sizeof(gyroRaw));
    std::memcpy(&frame[16], &rollValue, sizeof(rollValue));
    std::memcpy(&frame[20], &pitchValue, sizeof(pitchValue));
    std::memcpy(&frame[24], &yawValue, sizeof(yawValue));
    std::memcpy(&frame[28], &tempRaw, sizeof(tempRaw));

    for (uint8_t i = 0; i < 3U; ++i) {
        float accelG = accelMg[i] / 1000.0f;
        std::memcpy(&frame[30U + i * 4U], &accelG, sizeof(accelG));
        std::memcpy(&frame[42U + i * 4U], &gyroDps[i], sizeof(gyroDps[i]));
    }

    uint8_t checksum = 0;
    for (uint8_t i = 2; i <= 53U; ++i) {
        checksum = static_cast<uint8_t>(checksum + frame[i]);
    }
    frame[54] = checksum;
    frame[55] = 0x5A;

    uartSend(frame, sizeof(frame));
}

float Imu::getYawError(float targetYaw)
{
    return normalizeAngle(targetYaw - yaw());
}
