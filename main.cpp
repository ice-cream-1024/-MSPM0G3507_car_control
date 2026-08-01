#include <ti_msp_dl_config.h>
#include <FreeRTOS.h>
#include <task.h>
#include <cstdio>

/************* ???????? ************/

#include <include/user/Bluetooth.h>
#include <include/user/Encoder.h>
#include <include/user/Imu.h>
#include <include/user/Key.h>
#include <include/user/Led.h>
#include <include/user/Motor.h>
#include <include/user/MotorControl.h>
#include <include/user/Oled.h>
#include <include/user/Pid.h>
#include <include/user/Tracker.h>
#include <include/user/TuningConfig.h>
#include <include/user/TypeCUart.h>
#include <include/user/Ultrasonic.h>
#include <include/user/HTaskMenu.h>
#include <include/user/HTrackTask.h>
#include <include/user/BeamController.h>
#include <include/user/Vision.h>
#include <include/user/ZdtStepper.h>

/**************** ?????? ***************/

#define ENABLE_LED_TASK          0
#define ENABLE_BLUETOOTH_TASK    1
#define ENABLE_DEBUG_TASK        1
#define ENABLE_KEY_TASK          0
#define ENABLE_OLED_TASK         0
#define ENABLE_ULTRASONIC_TASK   0
#define ENABLE_CONTROL_TASK      0
#define ENABLE_ENCODER_BT_TASK   0
#define ENABLE_ENCODER_BT_REPORT 0
#define ENABLE_IMU_INIT          0
#define ENABLE_H_TASK_MENU_TASK  1
#define ENABLE_H_TRACK_CONTROL_TASK 1
#define ENABLE_H_MEASURE_TASK    0
#define ENABLE_H_BALL_TRACK_TASK 0
#define ENABLE_VISION_TASK       1
#define ENABLE_ZDT_STEPPER_TASK  1
#define ENABLE_BEAM_MOTOR_TASK   1
#define ENABLE_BEAM_AUTO_START_TEST 1

/************ FreeRtos ????? ************/

[[noreturn]] void vInitTask(void *pvParameters);
[[noreturn]] void vLedTask(void *pvParameters);
[[noreturn]] void vBluetoothTask(void *pvParameters);
[[noreturn]] void vDebugTask(void *pvParameters);
[[noreturn]] void vKeyTask(void *pvParameters);
[[noreturn]] void vOledTask(void *pvParameters);
[[noreturn]] void vUltrasonicTask(void *pvParameters);
[[noreturn]] void vControlTask(void *pvParameters);
[[noreturn]] void vEncoderBluetoothTask(void *pvParameters);
[[noreturn]] void vHTaskMenuTask(void *pvParameters);
[[noreturn]] void vHT2TrackControlTask(void *pvParameters);
[[noreturn]] void vHMeasureTask(void *pvParameters);
[[noreturn]] void vHBallTrackTask(void *pvParameters);
[[noreturn]] void vVisionTask(void *pvParameters);
[[noreturn]] void vZdtStepperTask(void *pvParameters);
[[noreturn]] void vBeamMotorTask(void *pvParameters);

// 菜单任务只写选择和请求，统一控制任务独占HTrackTask状态和电机。
static volatile uint8_t hControlMode = 0U;
static volatile bool hControlFinished = false;

[[maybe_unused]] static void sendTypeCPlot(const float *values, const uint8_t count)
{
    if (values == nullptr || count == 0U) {
        return;
    }

    for (uint8_t i = 0U; i < count; ++i) {
        if (i > 0U) {
            TypeCUart::send(",");
        }
        TypeCUart::sendFloat(values[i], 2U);
    }
    // VOFA+ FireWater协议以换行结束一帧，不使用方括号。
    TypeCUart::sendLine("");
}

static void initUserModules() {
    Led::init();
    Key::init();
    TypeCUart::init();
    Bluetooth::init();
    Oled::init();
    Ultrasonic::init();

    // MotorControl::init() ??????? PID?????????????
    MotorControl::init();
    ZdtStepper::init();
    Vision::init();
    BeamController::init();

    // IMU ?????????? I2C ???????????
    // ?? IMU ??? ENABLE_IMU_INIT ?? 1?????????
#if ENABLE_IMU_INIT
    Imu::init();
    Imu::calibrateGyroWithLed(LED1);
    Imu::resetYaw();
#endif
}

static void createApplicationTasks() {
#if ENABLE_LED_TASK
    xTaskCreate(vLedTask, "LedTask", 96, nullptr, 1, nullptr);
#endif

#if ENABLE_BLUETOOTH_TASK
    xTaskCreate(vBluetoothTask, "BluetoothTask", 160, nullptr, 2, nullptr);
#endif

#if ENABLE_DEBUG_TASK
    xTaskCreate(vDebugTask, "DebugTask", 256, nullptr, 1, nullptr);
#endif

#if ENABLE_KEY_TASK
    xTaskCreate(vKeyTask, "KeyTask", 128, nullptr, 2, nullptr);
#endif

#if ENABLE_OLED_TASK
    xTaskCreate(vOledTask, "OledTask", 256, nullptr, 1, nullptr);
#endif

#if ENABLE_ULTRASONIC_TASK
    xTaskCreate(vUltrasonicTask, "UltrasonicTask", 160, nullptr, 1, nullptr);
#endif

#if ENABLE_CONTROL_TASK
    xTaskCreate(vControlTask, "ControlTask", 192, nullptr, 3, nullptr);
#endif

#if ENABLE_ENCODER_BT_TASK
    xTaskCreate(vEncoderBluetoothTask, "EncBtTask", 192, nullptr, 3, nullptr);
#endif

#if ENABLE_H_TASK_MENU_TASK
    xTaskCreate(vHTaskMenuTask, "HTaskMenuTask", 256, nullptr, 1, nullptr);
#endif

#if ENABLE_H_TRACK_CONTROL_TASK
    xTaskCreate(vHT2TrackControlTask, "T2TrackControl", 192, nullptr, 3, nullptr);
#endif

#if ENABLE_H_MEASURE_TASK
    xTaskCreate(vHMeasureTask, "HMeasureTask", 192, nullptr, 3, nullptr);
#endif

#if ENABLE_H_BALL_TRACK_TASK
    xTaskCreate(vHBallTrackTask, "HBallTrackTask", 192, nullptr, 3, nullptr);
#endif

#if ENABLE_VISION_TASK
    xTaskCreate(vVisionTask, "VisionTask", 256, nullptr, 2, nullptr);
#endif

#if ENABLE_ZDT_STEPPER_TASK
    xTaskCreate(vZdtStepperTask, "ZdtStepperTask", 192, nullptr, 2, nullptr);
#endif

#if ENABLE_BEAM_MOTOR_TASK
    xTaskCreate(vBeamMotorTask, "BeamMotorTask", 384, nullptr, 4, nullptr);
#endif
}

[[noreturn]] void vInitTask(void *pvParameters) {
    (void) pvParameters;

    initUserModules();
    createApplicationTasks();

    vTaskDelete(nullptr);

    while (true) {
        vTaskDelay(portMAX_DELAY);
    }
}

[[noreturn]] void vLedTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        Led::on(LED0);
        vTaskDelay(pdMS_TO_TICKS(500));
        Led::off(LED0);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

[[noreturn]] void vBluetoothTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        Bluetooth::process();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

[[noreturn]] void vHTaskMenuTask(void *pvParameters) {
    (void) pvParameters;

    HTaskMenu::init();

    uint8_t previousMode = 0U;

    while (true) {
        HTaskMenu::process();

        uint8_t selectedMode = 0U;
        if (HTaskMenu::selectedTask() == HTaskMenu::TaskId::TrackLapAndStop) {
            selectedMode = 2U;
        } else if (HTaskMenu::selectedTask() == HTaskMenu::TaskId::AToBCenter) {
            selectedMode = 4U;
        }

        const bool taskRunning = HTaskMenu::isRunning() && selectedMode != 0U;
        if (taskRunning && previousMode == 0U) {
            hControlFinished = false;
            hControlMode = selectedMode;
            Tuning::hTrackStartRequest = true;
        } else if (!taskRunning && previousMode != 0U) {
            // 菜单完成、KEY2急停或KEY1长按返回时，统一通知控制任务停止。
            hControlMode = 0U;
            Tuning::hTrackStopRequest = true;
        }

        if (taskRunning && hControlFinished) {
            HTaskMenu::finishTask();
        }

        previousMode = taskRunning ? selectedMode : 0U;
        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}

[[noreturn]] void vHT2TrackControlTask(void *pvParameters) {
    (void) pvParameters;

    constexpr float kT2TrackSpeed = 670.0f;
    constexpr uint8_t kT2TrackPidId = 1U;
    constexpr float kT4TrackSpeed = 300.0f;
    constexpr uint8_t kT4TrackPidId = 2U;

    HTrackTask::init();
    uint8_t lastControlMode = 0U;

    while (true) {
        const uint8_t mode = hControlMode != 0U ? hControlMode : lastControlMode;
        if (mode == 2U) {
            HTrackTask::singleCarTrack(kT2TrackSpeed, kT2TrackPidId);
            if (HTrackTask::isSingleCarFinished()) {
                hControlFinished = true;
            }
        } else if (mode == 4U) {
            HTrackTask::trackWithBall(kT4TrackSpeed, kT4TrackPidId);
            if (HTrackTask::isBallTrackFinished()) {
                hControlFinished = true;
            }
        }

        if (hControlMode != 0U) {
            lastControlMode = hControlMode;
        }
        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}

[[noreturn]] void vHMeasureTask(void *pvParameters) {
    (void) pvParameters;

    constexpr float kMeasureSpeed = 300.0f;
    constexpr uint8_t kMeasureLapCount = 4U;
    constexpr uint8_t kMeasurePidId = 2U;

    HTrackTask::init();

    while (true) {
        // 函数1：速度500、使用PID2，手动KEY1开始/KEY2结束每一圈，共测4圈。
        HTrackTask::measureField(kMeasureSpeed,
                                 kMeasureLapCount,
                                 kMeasurePidId);
        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}

[[noreturn]] void vHBallTrackTask(void *pvParameters) {
    (void) pvParameters;

    constexpr float kBallTrackSpeed = 300.0f;
    constexpr uint8_t kBallTrackPidId = 2U;

    HTrackTask::init();

    while (true) {
        // 问题4 A到B：速度500、带小球循迹PID2，KEY1开始，KEY2急停。
        HTrackTask::trackWithBall(kBallTrackSpeed, kBallTrackPidId);
        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}

[[noreturn]] void vVisionTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        Vision::inject();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

[[noreturn]] void vZdtStepperTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        ZdtStepper::inject();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

[[noreturn]] void vBeamMotorTask(void *pvParameters) {
    (void) pvParameters;

    bool previousKey3 = false;
    bool beamWasActive = false;

    while (true) {
        /* 独立钢珠控制：上电后直接运行，不依赖OLED菜单或T4任务。 */
        const bool t4Running = ENABLE_BEAM_AUTO_START_TEST != 0;
        if (t4Running) {
            /* KEY3：机械横梁水平时，将当前步进位置设为零点。 */
            const bool key3 = Key::isDown(KEY3);
            if (key3 && !previousKey3) {
                const ZdtStepperState stepper = ZdtStepper::getState();
                if (stepper.online && stepper.enabled && stepper.configured) {
                    BeamController::resetToHorizontal();
                }
            }
            previousKey3 = key3;

            BeamController::inject();
            beamWasActive = true;
        } else {
            previousKey3 = false;
            if (beamWasActive) {
                ZdtStepper::stop();
                beamWasActive = false;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

[[noreturn]] void vDebugTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        Bluetooth::sendPendingSliderAck();

        char trackerRaw[TRACKER_SENSOR_COUNT + 1];
        char trackPacket[32];
        Tracker::getRawString(trackerRaw);
        std::snprintf(trackPacket,
                      sizeof(trackPacket),
                      "[track,%s]\r\n",
                      trackerRaw);
        Bluetooth::send(trackPacket);

        uint8_t markerRaw = 0U;
        uint8_t markerPhase = 0U;
        uint8_t markerReason = 0U;
        bool markerEvent = false;
        taskENTER_CRITICAL();
        if (Tuning::hTrackMarkerEvent) {
            markerRaw = Tuning::hTrackMarkerRaw;
            markerPhase = Tuning::hTrackMarkerPhase;
            markerReason = Tuning::hTrackMarkerReason;
            Tuning::hTrackMarkerEvent = false;
            markerEvent = true;
        }
        taskEXIT_CRITICAL();

        if (markerEvent) {
            char rawText[9];
            char sensorText[TRACKER_SENSOR_COUNT + 1];
            uint8_t sensorCount = 0U;
            for (uint8_t index = 0U; index < TRACKER_SENSOR_COUNT; ++index) {
                const bool black =
                    (markerRaw & static_cast<uint8_t>(1U << index)) != 0U;
                rawText[index] = black ? '1' : '0';
                if (black) {
                    sensorText[sensorCount++] =
                        static_cast<char>('1' + index);
                }
            }
            rawText[TRACKER_SENSOR_COUNT] = '\0';
            sensorText[sensorCount] = '\0';

            const char *phaseText = markerPhase == 0U
                                        ? "FORWARD"
                                        : markerPhase == 1U
                                            ? "SEARCH"
                                            : "RETURN";
            const char *reasonText = markerReason == 1U
                                         ? "ENCODER"
                                         : markerReason == 2U
                                             ? "NO_MARKER"
                                             : "MARKER";
            char markerText[128];
            std::snprintf(markerText,
                          sizeof(markerText),
                          "T2_BLACK phase=%s reason=%s raw=%s sensors=%s\r\n",
                          phaseText,
                          reasonText,
                          rawText,
                          sensorText);
            Bluetooth::send(markerText);
        }

        bool encoderStopEvent = false;
        taskENTER_CRITICAL();
        if (Tuning::hTrackEncoderStopEvent) {
            Tuning::hTrackEncoderStopEvent = false;
            encoderStopEvent = true;
        }
        taskEXIT_CRITICAL();

        if (encoderStopEvent) {
            Bluetooth::send("T2_STOP_REASON=ENCODER\r\n");
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
[[noreturn]] void vKeyTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        if (Key::isDown(KEY1)) {
            Led::on(LED2);
        } else {
            Led::off(LED2);
        }

        if (Key::isDown(KEY2)) {
            Led::buzzerOn();
        } else {
            Led::buzzerOff();
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

[[noreturn]] void vOledTask(void *pvParameters) {
    (void) pvParameters;

    char trackerRaw[9];
    char leftText[24];
    char rightText[24];
    char encoderLevelText[24];

    while (true) {
        Tracker::getRawString(trackerRaw);

        std::snprintf(leftText, sizeof(leftText), "L:%lld", static_cast<long long>(Encoder::getLeftTotal()));
        std::snprintf(rightText, sizeof(rightText), "R:%lld", static_cast<long long>(Encoder::getRightTotal()));
        std::snprintf(encoderLevelText, sizeof(encoderLevelText), "AB:%u%u %u%u",
                      static_cast<unsigned>(Encoder::leftALevel()),
                      static_cast<unsigned>(Encoder::leftBLevel()),
                      static_cast<unsigned>(Encoder::rightALevel()),
                      static_cast<unsigned>(Encoder::rightBLevel()));

        Oled::clear();
        Oled::printAscii(0, 0, "TRACK:", &afont8x6);
        Oled::printAscii(42, 0, trackerRaw, &afont8x6);
        Oled::printAscii(0, 12, leftText, &afont8x6);
        Oled::printAscii(0, 24, rightText, &afont8x6);
        Oled::printAscii(0, 36, encoderLevelText, &afont8x6);
        Oled::show();

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
[[noreturn]] void vUltrasonicTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        Ultrasonic::measure();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

[[noreturn]] void vControlTask(void *pvParameters) {
    (void) pvParameters;

    Motor::stop();

    uint8_t controlDivider = 0;
    bool trackingMode = false;
    uint8_t blackSamples = 0;
    uint8_t whiteSamples = 0;

    while (true) {
        // 编码器已改为 GPIO 中断计数，这里只保留 1ms 控制任务节拍。
        ++controlDivider;
        if (controlDivider >= 20U) {
            controlDivider = 0;

            // 滑块 1/2/3 分别调整循迹 PID 的 Kp/Ki/Kd。
            TurnErrorPid.Kp = Tuning::bluetoothSlider1;
            TurnErrorPid.Ki = Tuning::bluetoothSlider2;
            TurnErrorPid.Kd = Tuning::bluetoothSlider3;

            const float speed = Tuning::bluetoothSlider4;
            const float remoteDiff = Tuning::bluetoothSlider5;
            const uint8_t trackRaw = Tracker::readRaw();

            if (trackRaw != 0U) {
                blackSamples = blackSamples < 2U ? blackSamples + 1U : blackSamples;
                whiteSamples = 0U;
            } else {
                blackSamples = 0U;
                whiteSamples = whiteSamples < 5U ? whiteSamples + 1U : whiteSamples;
            }

            if (!trackingMode && blackSamples >= 2U) {
                trackingMode = true;
            }
            if (trackingMode && whiteSamples >= 5U) {
                trackingMode = false;
            }

            if (speed == 0.0f) {
                trackingMode = false;
                blackSamples = 0U;
                whiteSamples = 0U;
                Tuning::trackerMode = 0.0f;
                Tuning::trackerError = 0.0f;
                Tuning::trackerDiff = 0.0f;
                MotorControl::stop();
            } else if (trackingMode) {
                Tuning::trackerMode = 1.0f;
                MotorControl::lineTrack(speed);
            } else {
                Tuning::trackerMode = 0.0f;
                Tuning::trackerError = 0.0f;
                Tuning::trackerDiff = 0.0f;
                MotorControl::speedClosedLoopBySpeedDiff(speed, remoteDiff);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
/***************** ??? ******************/

[[noreturn]] void vEncoderBluetoothTask(void *pvParameters) {
    (void) pvParameters;

    int64_t lastLeft = Encoder::getLeftTotal();
    int64_t lastRight = Encoder::getRightTotal();
    char text[48];

    while (true) {
#if ENABLE_ENCODER_BT_REPORT
        const int64_t left = Encoder::getLeftTotal();
        const int64_t right = Encoder::getRightTotal();

        if (left != lastLeft || right != lastRight) {
            std::snprintf(text, sizeof(text), "E:L%lld,R%lld\r\n",
                          static_cast<long long>(left),
                          static_cast<long long>(right));
            Bluetooth::send(text);
            lastLeft = left;
            lastRight = right;
        }
#endif

        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
int main() {
    /*** SysConfig ??? ***/
    SYSCFG_DL_init();

    /*** FreeRtos ????? ***/
    xTaskCreate(vInitTask, "InitTask", 512, nullptr, 3, nullptr);

    /*** ?? FreeRtos ***/
    vTaskStartScheduler();

    return 0;
}

/************ FreeRtos ?????? ************/

#ifdef __cplusplus
extern "C" {
#endif

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    /* ????????? */
    /* ?????????????? */

    /* ??:
     * xTask - ??????????
     * pcTaskName - ??????????
     */

    (void) xTask;
    (void) pcTaskName;

    while (1) {
        /* ?????????????????LED??????? */
    }
}

/* ???????????? */
static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[configMINIMAL_STACK_SIZE];

/* ??????? */
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize) {
    /* ?????????????????? */
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;

    /* ???????????????? */
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;

    /* ?????? */
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}


/* ???????????? */
static StaticTask_t xTimerTaskTCB;
static StackType_t uxTimerTaskStack[configTIMER_TASK_STACK_DEPTH];

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize) {
    /* ??????????????????? */
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;

    /* ????????????????? */
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;

    /* ?????? */
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

#ifdef __cplusplus
}
#endif












