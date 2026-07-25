#include <ti_msp_dl_config.h>
#include <FreeRTOS.h>
#include <task.h>

/************* 用户模块引入部分 ************/

#include <include/user/Bluetooth.h>
#include <include/user/Encoder.h>
#include <include/user/Imu.h>
#include <include/user/Key.h>
#include <include/user/Led.h>
#include <include/user/Motor.h>
#include <include/user/MotorControl.h>
#include <include/user/Oled.h>
#include <include/user/Tracker.h>
#include <include/user/TypeCUart.h>
#include <include/user/Ultrasonic.h>

/**************** 测试任务开关 ***************/

#define ENABLE_LED_TASK          1
#define ENABLE_BLUETOOTH_TASK    1
#define ENABLE_DEBUG_TASK        1
#define ENABLE_KEY_TASK          1
#define ENABLE_OLED_TASK         1
#define ENABLE_ULTRASONIC_TASK   1
#define ENABLE_CONTROL_TASK      1
#define ENABLE_IMU_INIT          0

/************ FreeRtos 任务定义区 ************/

[[noreturn]] void vInitTask(void *pvParameters);
[[noreturn]] void vLedTask(void *pvParameters);
[[noreturn]] void vBluetoothTask(void *pvParameters);
[[noreturn]] void vDebugTask(void *pvParameters);
[[noreturn]] void vKeyTask(void *pvParameters);
[[noreturn]] void vOledTask(void *pvParameters);
[[noreturn]] void vUltrasonicTask(void *pvParameters);
[[noreturn]] void vControlTask(void *pvParameters);

static void initUserModules() {
    Led::init();
    Key::init();
    TypeCUart::init();
    Bluetooth::init();
    Oled::init();
    Ultrasonic::init();

    // MotorControl::init() 内部统一初始化 PID、电机、编码器、循迹模块。
    MotorControl::init();

    // IMU 没接时保持关闭，避免 I2C 超时导致上电等待很久。
    // 插上 IMU 后，把 ENABLE_IMU_INIT 改成 1，再重新编译烧录。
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
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

[[noreturn]] void vDebugTask(void *pvParameters) {
    (void) pvParameters;

    char trackerRaw[9];

    while (true) {
        Tracker::getRawString(trackerRaw);

        Bluetooth::send("[track,");
        Bluetooth::send(trackerRaw);
        Bluetooth::send("]\r\n");

        // 这里用累计脉冲，不会清零 Encoder::getLeft()/getRight() 给控制任务用的周期脉冲。
        Bluetooth::sendPlot(static_cast<float>(Encoder::getLeftTotal()),
                            static_cast<float>(Encoder::getRightTotal()));

        vTaskDelay(pdMS_TO_TICKS(300));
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

    while (true) {
        Tracker::getRawString(trackerRaw);

        Oled::clear();
        Oled::printAscii(0, 0, "TiSmartCar", &afont8x6);
        Oled::printAscii(0, 12, "TRACK:", &afont8x6);
        Oled::printAscii(42, 12, trackerRaw, &afont8x6);
        Oled::show();

        vTaskDelay(pdMS_TO_TICKS(200));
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

    while (true) {
        // 测试阶段控制任务先占位，不主动跑车。
        // 后面确认电机、编码器、循迹正常后，再把这里换成 MotorControl::straightByEncoder() 或 lineTrack()。
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/***************** 主函数 ******************/

int main() {
    /*** SysConfig 初始化 ***/
    SYSCFG_DL_init();

    /*** FreeRtos 初始化任务 ***/
    xTaskCreate(vInitTask, "InitTask", 512, nullptr, 3, nullptr);

    /*** 启动 FreeRtos ***/
    vTaskStartScheduler();

    return 0;
}

/************ FreeRtos 错误处理部分 ************/

#ifdef __cplusplus
extern "C" {
#endif

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    /* 栈溢出时的处理代码 */
    /* 例如，打印错误信息并重置系统 */

    /* 参数:
     * xTask - 发生栈溢出任务的句柄
     * pcTaskName - 发生栈溢出的任务名称
     */

    (void) xTask;
    (void) pcTaskName;

    while (1) {
        /* 可以在此处添加错误处理代码，如闪烁LED或输出调试信息 */
    }
}

/* 在全局范围内定义存储空间 */
static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[configMINIMAL_STACK_SIZE];

/* 实现所需的函数 */
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize) {
    /* 传递静态分配的空闲任务数据结构的地址 */
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;

    /* 传递静态分配的空闲任务堆栈的地址 */
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;

    /* 传递堆栈大小 */
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}


/* 为定时器任务定义静态内存 */
static StaticTask_t xTimerTaskTCB;
static StackType_t uxTimerTaskStack[configTIMER_TASK_STACK_DEPTH];

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize) {
    /* 传递静态分配的定时器任务数据结构的地址 */
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;

    /* 传递静态分配的定时器任务堆栈的地址 */
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;

    /* 传递堆栈大小 */
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

#ifdef __cplusplus
}
#endif


