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
#include <include/user/Tracker.h>
#include <include/user/TuningConfig.h>
#include <include/user/TypeCUart.h>
#include <include/user/Ultrasonic.h>

/**************** ?????? ***************/

#define ENABLE_LED_TASK          1
#define ENABLE_BLUETOOTH_TASK    1
#define ENABLE_DEBUG_TASK        1
#define ENABLE_KEY_TASK          1
#define ENABLE_OLED_TASK         1
#define ENABLE_ULTRASONIC_TASK   0
#define ENABLE_CONTROL_TASK      1
#define ENABLE_ENCODER_BT_TASK   0
#define ENABLE_ENCODER_BT_REPORT 0
#define ENABLE_IMU_INIT          0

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

static void initUserModules() {
    Led::init();
    Key::init();
    TypeCUart::init();
    Bluetooth::init();
    Oled::init();
    Ultrasonic::init();

    // MotorControl::init() ??????? PID?????????????
    MotorControl::init();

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

[[noreturn]] void vDebugTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        const float values[4] = {
            Tuning::speedTestRightPwm,
            Tuning::speedTestRightPulse,
            Tuning::speedTestRightFilteredPulse,
            Tuning::speedTestRightSpeed,
        };
        Bluetooth::sendPlot(values, 4);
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

    constexpr uint8_t SPEED_SAMPLE_PERIOD_MS = 20U;

    uint8_t speedDivider = 0;

    while (true) {
        // 编码器已改为 GPIO 中断计数，这里只保留 1ms 控制任务节拍。
        ++speedDivider;
        if (speedDivider >= SPEED_SAMPLE_PERIOD_MS) {
            speedDivider = 0;

            // joystick 包格式：[joystick,数1,左PWM,数3,右PWM]
            // 当前分支只测试“给 PWM 后编码器速度是多少”，不做速度 PID 闭环。
            const float leftPwm = Tuning::bluetoothJoystickSpeed;
            const float rightPwm = Tuning::bluetoothJoystickRv;
            int64_t leftPulse = 0;
            int64_t rightPulse = 0;
            float rightFilteredPulse = 0.0f;
            float leftSpeedPps = 0.0f;
            float rightSpeedPps = 0.0f;
            Encoder::sampleSpeed(SPEED_SAMPLE_PERIOD_MS,
                                 rightPwm < 0.0f,
                                 leftPulse, rightPulse, rightFilteredPulse,
                                 leftSpeedPps, rightSpeedPps);

            Motor::move(leftPwm, rightPwm);

            Tuning::speedTestLeftPwm = leftPwm;
            Tuning::speedTestLeftPulse = static_cast<float>(leftPulse);
            Tuning::speedTestLeftSpeed = leftSpeedPps;
            Tuning::speedTestRightPwm = rightPwm;
            Tuning::speedTestRightPulse = static_cast<float>(rightPulse);
            Tuning::speedTestRightFilteredPulse = static_cast<float>(rightFilteredPulse);
            Tuning::speedTestRightSpeed = rightSpeedPps;
        }

        vTaskDelay(pdMS_TO_TICKS(1));
    }
}/***************** ??? ******************/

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












