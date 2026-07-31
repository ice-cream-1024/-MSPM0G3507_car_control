#include <ti_msp_dl_config.h>
#include <FreeRTOS.h>
#include <task.h>
#include <cstdio>
#include <cstdlib>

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
#include <include/user/ZdtStepper.h>
#include <include/user/Vision.h>
#include <include/user/BeamController.h>

/**************** ?????? ***************/

#define ENABLE_LED_TASK          0
#define ENABLE_BLUETOOTH_TASK    0
#define ENABLE_DEBUG_TASK        0
#define ENABLE_KEY_TASK          0
#define ENABLE_OLED_TASK         0
#define ENABLE_ULTRASONIC_TASK   0
#define ENABLE_CONTROL_TASK      0
#define ENABLE_ENCODER_BT_TASK   0
#define ENABLE_ENCODER_BT_REPORT 0
#define ENABLE_IMU_INIT          0
#define ENABLE_IMU_TEST_TASK     0
#define ENABLE_TYPEC_TEST_TASK   0
#define ENABLE_ZDT_STEPPER_TASK  1
#define ENABLE_ZDT_TEST_TASK     0
#define ENABLE_ZDT_LOOPBACK_TASK 0
#define ENABLE_ZDT_RAW_CAPTURE_TASK 0
#define ENABLE_ZDT_TYPEC_COMMAND_TASK 0
#define ENABLE_ZDT_BLUETOOTH_TASK 0
#define ENABLE_VISION_TASK        1
#define ENABLE_VISION_TEST_TASK   1
#define ENABLE_BEAM_MOTOR_TASK    1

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
[[noreturn]] void vImuTestTask(void *pvParameters);
[[noreturn]] void vTypeCUartTestTask(void *pvParameters);
[[noreturn]] void vZdtStepperTask(void *pvParameters);
[[noreturn]] void vZdtTestTask(void *pvParameters);
[[noreturn]] void vZdtUartLoopbackTask(void *pvParameters);
[[noreturn]] void vZdtRawCaptureTask(void *pvParameters);
[[noreturn]] void vZdtTypeCCommandTask(void *pvParameters);
[[noreturn]] void vZdtBluetoothTask(void *pvParameters);
[[noreturn]] void vVisionTask(void *pvParameters);
[[noreturn]] void vVisionTestTask(void *pvParameters);
[[noreturn]] void vBeamMotorTask(void *pvParameters);

// Type-C 测试任务创建状态: 调试 vTypeCUartTestTask 是否成功创建
static TaskHandle_t xTypeCUartTestTaskHandle = nullptr;
static BaseType_t xTypeCUartTestTaskCreated = pdFAIL;

static void initUserModules() {
    Key::init();
    TypeCUart::init();
    ZdtStepper::init();
    Vision::init();
    BeamController::init();
}

static void createApplicationTasks() {
#if ENABLE_LED_TASK
    xTaskCreate(vLedTask, "LedTask", 96, nullptr, 1, nullptr);
#endif

#if ENABLE_BLUETOOTH_TASK
    // 蓝牙发送使用阻塞式 UART，不能压住 LED 和其他实时任务。
    // 滑块解析使用 strtof，需要比按键解析更大的任务栈。
    xTaskCreate(vBluetoothTask, "BluetoothTask", 512, nullptr, 1, nullptr);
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

#if ENABLE_TYPEC_TEST_TASK
    xTypeCUartTestTaskCreated = xTaskCreate(
        vTypeCUartTestTask, "TypeCUartTestTask", 128, nullptr, 1,
        &xTypeCUartTestTaskHandle);
#endif

#if ENABLE_IMU_TEST_TASK
    const BaseType_t imuTaskResult =
        xTaskCreate(vImuTestTask, "ImuTestTask", 512, nullptr, 1, nullptr);
    TypeCUart::sendLine(imuTaskResult == pdPASS ? "IMU_TASK_OK" : "IMU_TASK_FAIL");
#endif

#if ENABLE_ZDT_STEPPER_TASK
    xTaskCreate(vZdtStepperTask, "ZdtStepperTask", 192, nullptr, 2, nullptr);
#endif

#if ENABLE_ZDT_TEST_TASK
    xTaskCreate(vZdtTestTask, "ZdtTestTask", 256, nullptr, 1, nullptr);
#endif

#if ENABLE_ZDT_LOOPBACK_TASK
    xTaskCreate(vZdtUartLoopbackTask, "ZdtLoopbackTask", 192, nullptr, 1, nullptr);
#endif

#if ENABLE_ZDT_RAW_CAPTURE_TASK
    xTaskCreate(vZdtRawCaptureTask, "ZdtRawCaptureTask", 192, nullptr, 2, nullptr);
#endif

#if ENABLE_ZDT_TYPEC_COMMAND_TASK
    xTaskCreate(vZdtTypeCCommandTask, "ZdtTypeCCommandTask", 256, nullptr, 2, nullptr);
#endif

#if ENABLE_ZDT_BLUETOOTH_TASK
    // 只负责搬运蓝牙目标值，不在高优先级任务中阻塞发送 Type-C 文本。
    xTaskCreate(vZdtBluetoothTask, "ZdtBluetoothTask", 256, nullptr, 1, nullptr);
#endif

#if ENABLE_VISION_TASK
    xTaskCreate(vVisionTask, "VisionTask", 256, nullptr, 2, nullptr);
#endif

#if ENABLE_VISION_TEST_TASK
    xTaskCreate(vVisionTestTask, "VisionTestTask", 512, nullptr, 1, nullptr);
#endif

#if ENABLE_BEAM_MOTOR_TASK
    xTaskCreate(vBeamMotorTask, "BeamMotorTask", 384, nullptr, 3, nullptr);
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
        // 滑块解析后异步回传确认，避免依赖已关闭的 DebugTask。
        Bluetooth::sendPendingSliderAck();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

[[noreturn]] void vDebugTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(20));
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
    while (true) {
        // 编码器已改为 GPIO 中断计数，相对角度直行控制每20ms运行一次。
        ++controlDivider;
        if (controlDivider >= 20U) {
            controlDivider = 0;

            // 当前只测试相对角度直行：滑块1/2/3对应直行角度 PID。
            straightJiaoduPid.Kp = Tuning::bluetoothSlider1;
            straightJiaoduPid.Ki = Tuning::bluetoothSlider2;
            straightJiaoduPid.Kd = Tuning::bluetoothSlider3;

            // 滑块4是目标速度，滑块5是相对角度：正数右转，负数左转。
            MotorControl::straightWithRelativeAngle(
                Tuning::bluetoothSlider4,
                Tuning::bluetoothSlider5);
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
[[noreturn]] void vTypeCUartTestTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        TypeCUart::sendLine("TYPEC_TX_OK");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

[[noreturn]] void vVisionTask(void *pvParameters)
{
    (void) pvParameters;

    while (true) {
        Vision::inject();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

[[noreturn]] void vBeamMotorTask(void *pvParameters)
{
    (void) pvParameters;

    bool previousKey3 = false;

    while (true) {
        /* KEY3：机械横梁已经水平时，将当前位置设为ZDT零点。 */
        const bool key3 = Key::isDown(KEY3);
        if (key3 && !previousKey3) {
            const ZdtStepperState stepper = ZdtStepper::getState();
            if (stepper.online && stepper.enabled && stepper.configured) {
                BeamController::resetToHorizontal();
            }
        }
        previousKey3 = key3;

        /* 只有检测到钢球且ZDT已就绪时，才发送新的目标角度。 */
        BeamController::inject();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

[[noreturn]] void vVisionTestTask(void *pvParameters)
{
    (void) pvParameters;

    float previousMotorAngle = 0.0f;
    float previousActualMotorAngle = 0.0f;
    bool hasPreviousMotorAngle = false;
    float previousBallPosition = 0.0f;
    float previousBallVelocity = 0.0f;

    while (true) {
        VisionBallState state{};
        if (!Vision::pollBallState(&state)) {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }

        const bool calculated = BeamController::calculateOnly(state);

        /* 识别有效时更新；识别丢失时保持上一帧有效状态。 */
        const float outputPosition = state.detected
            ? state.ballXMm
            : previousBallPosition;
        const float outputVelocity = state.detected
            ? state.velocityMmPerS
            : previousBallVelocity;

        if (state.detected) {
            previousBallPosition = state.ballXMm;
            previousBallVelocity = state.velocityMmPerS;
        }

        /* VOFA五通道：位置、速度、目标角度、实际角度、目标角度变化量。 */
        TypeCUart::sendFloat(outputPosition, 2);
        TypeCUart::send(",");
        TypeCUart::sendFloat(outputVelocity, 2);
        TypeCUart::send(",");

        if (calculated) {
            const ZdtStepperState stepper = ZdtStepper::getState();
            /* 目标和实际都使用ZDT状态中的同一角度坐标，便于直接比较。 */
            const float motorAngle = stepper.targetAngleDeg;
            const float actualMotorAngle = stepper.actualAngleDeg;
            const float relativeAngle = hasPreviousMotorAngle
                ? motorAngle - previousMotorAngle
                : 0.0f;

            TypeCUart::sendFloat(motorAngle, 2);
            TypeCUart::send(",");
            TypeCUart::sendFloat(actualMotorAngle, 2);
            TypeCUart::send(",");
            TypeCUart::sendFloat(relativeAngle, 2);
            TypeCUart::sendLine("");

            previousMotorAngle = motorAngle;
            previousActualMotorAngle = actualMotorAngle;
            hasPreviousMotorAngle = true;
        } else {
            /* 未检测到钢球时五个通道全部保持上一帧有效状态。 */
            TypeCUart::sendFloat(previousMotorAngle, 2);
            TypeCUart::send(",");
            TypeCUart::sendFloat(previousActualMotorAngle, 2);
            TypeCUart::send(",0.00");
            TypeCUart::sendLine("");
        }
    }
}

[[noreturn]] void vImuTestTask(void *pvParameters) {
    (void) pvParameters;

    uint8_t outputDivider = 0U;

    while (true) {
        Imu::update();
        ++outputDivider;

        // IMU 以 5ms 周期解算；Type-C 仅低频输出 yaw，避免阻塞蓝牙任务。
        if (outputDivider >= 20U) {
            outputDivider = 0U;
            char yawText[24];
            std::snprintf(yawText, sizeof(yawText), "yaw:%.2f", Imu::yaw());
            TypeCUart::sendLine(yawText);
        }

        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

[[noreturn]] void vZdtStepperTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        ZdtStepper::inject();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

static const char *zdtErrorText(const ZdtStepperError error) {
    switch (error) {
        case ZdtStepperError::None:
            return "NONE";
        case ZdtStepperError::Timeout:
            return "TIMEOUT";
        case ZdtStepperError::ParameterError:
            return "PARAMETER_OR_PROTECTION";
        case ZdtStepperError::FrameError:
            return "FRAME";
        case ZdtStepperError::MotorProtection:
            return "MOTOR_PROTECTION";
        case ZdtStepperError::NotConfigured:
            return "NOT_CONFIGURED";
        default:
            return "UNKNOWN";
    }
}

static void sendZdtHexFrame(const char *label, const uint8_t *frame,
                            const uint8_t length) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    TypeCUart::send(label);
    for (uint8_t i = 0U; i < length; ++i) {
        TypeCUart::send(i == 0U ? "" : " ");
        char byteText[3] = {
            kHex[(frame[i] >> 4U) & 0x0FU],
            kHex[frame[i] & 0x0FU],
            '\0'
        };
        TypeCUart::send(byteText);
    }
}

[[noreturn]] void vZdtUartLoopbackTask(void *pvParameters) {
    (void) pvParameters;

    static constexpr uint8_t kTestFrame[] = {0x55U, 0xAAU, 0x01U, 0xF3U, 0x6BU};

    while (true) {
        uint8_t discarded = 0U;
        while (DL_UART_receiveDataCheck(ZDT_MOTOR_INST, &discarded)) {
            // 清理上一轮残留数据，保证本轮只检查当前发送帧的回环结果。
        }

        uint8_t received[sizeof(kTestFrame)]{};
        uint8_t receivedLength = 0U;
        for (const uint8_t expectedByte : kTestFrame) {
            DL_UART_transmitDataBlocking(ZDT_MOTOR_INST, expectedByte);

            const TickType_t deadline =
                xTaskGetTickCount() + pdMS_TO_TICKS(10U);
            uint8_t receivedByte = 0U;
            bool receivedOne = false;
            while (xTaskGetTickCount() < deadline) {
                if (DL_UART_receiveDataCheck(ZDT_MOTOR_INST, &receivedByte)) {
                    receivedOne = true;
                    break;
                }
                taskYIELD();
            }

            if (!receivedOne) {
                break;
            }
            received[receivedLength++] = receivedByte;
        }

        bool matched = receivedLength == sizeof(kTestFrame);
        for (uint8_t i = 0U; matched && i < receivedLength; ++i) {
            matched = received[i] == kTestFrame[i];
        }

        TypeCUart::send("UART2_LOOP ");
        sendZdtHexFrame("tx=", kTestFrame, sizeof(kTestFrame));
        TypeCUart::send(" ");
        sendZdtHexFrame("rx=", received, receivedLength);
        TypeCUart::send(" len=");
        TypeCUart::sendInt(receivedLength);
        TypeCUart::send(" result=");
        TypeCUart::sendLine(matched ? "PASS" : "FAIL");

        vTaskDelay(pdMS_TO_TICKS(1000U));
    }
}

[[noreturn]] void vZdtRawCaptureTask(void *pvParameters) {
    (void) pvParameters;

    static constexpr uint8_t kEnableFrame[] = {
        0x01U, 0xF3U, 0xABU, 0x01U, 0x00U, 0x6BU
    };
    static constexpr uint8_t kFastConfigFrame[] = {
        0x01U, 0xF1U, 0x00U, 0x1EU, 0x64U, 0x00U, 0x00U, 0x6BU
    };
    static constexpr uint8_t kReadPositionFrame[] = {0x01U, 0x36U, 0x6BU};
    struct RawCommand {
        const char *name;
        const uint8_t *frame;
        uint8_t length;
    };
    static constexpr RawCommand kCommands[] = {
        {"F3", kEnableFrame, sizeof(kEnableFrame)},
        {"F1", kFastConfigFrame, sizeof(kFastConfigFrame)},
        {"36", kReadPositionFrame, sizeof(kReadPositionFrame)}
    };
    static constexpr uint8_t kCaptureLength = 32U;
    uint8_t commandIndex = 0U;

    while (true) {
        const RawCommand &command = kCommands[commandIndex];
        ++commandIndex;
        if (commandIndex >= (sizeof(kCommands) / sizeof(kCommands[0]))) {
            commandIndex = 0U;
        }

        uint8_t discarded = 0U;
        while (DL_UART_receiveDataCheck(ZDT_MOTOR_INST, &discarded)) {
            // 清理上一轮残留数据，保证本轮只分析当前命令的返回。
        }

        for (uint8_t i = 0U; i < command.length; ++i) {
            DL_UART_transmitDataBlocking(ZDT_MOTOR_INST, command.frame[i]);
        }

        uint8_t received[kCaptureLength]{};
        uint8_t receivedLength = 0U;
        const TickType_t deadline =
            xTaskGetTickCount() + pdMS_TO_TICKS(20U);

        while (xTaskGetTickCount() < deadline) {
            uint8_t byte = 0U;
            if (DL_UART_receiveDataCheck(ZDT_MOTOR_INST, &byte)) {
                if (receivedLength < kCaptureLength) {
                    received[receivedLength++] = byte;
                }
            } else {
                taskYIELD();
            }
        }

        TypeCUart::send("ZDT_RAW cmd=");
        TypeCUart::send(command.name);
        TypeCUart::send(" ");
        sendZdtHexFrame("tx=", command.frame, command.length);
        TypeCUart::send(" ");
        sendZdtHexFrame("rx=", received, receivedLength);
        TypeCUart::send(" len=");
        TypeCUart::sendInt(receivedLength);
        TypeCUart::sendLine("");

        vTaskDelay(pdMS_TO_TICKS(1000U));
    }
}

static void applyTypeCAngle(const float angle) {
    const ZdtStepperState state = ZdtStepper::getState();
    if (!state.online || !state.configured) {
        TypeCUart::sendLine("ZDT_TARGET_NOT_READY");
    } else if (ZdtStepper::setAngle(angle)) {
        TypeCUart::send("ZDT_TARGET=");
        TypeCUart::sendFloat(angle, 2);
        TypeCUart::sendLine("deg");
    } else {
        TypeCUart::sendLine("ZDT_TARGET_REJECTED");
    }
}

[[noreturn]] void vZdtTypeCCommandTask(void *pvParameters) {
    (void) pvParameters;

    while (true) {
        uint8_t byte = 0U;
        while (TypeCUart::receiveByte(&byte)) {
            if (byte >= static_cast<uint8_t>('0') &&
                byte <= static_cast<uint8_t>('9')) {
                // 单字节调试命令：发送字符 1 就设置目标 1°，发送 2 就设置目标 2°。
                applyTypeCAngle(static_cast<float>(byte - static_cast<uint8_t>('0')));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1U));
    }
}

[[noreturn]] void vZdtBluetoothTask(void *pvParameters) {
    (void) pvParameters;

    // 当前 ZDT 测试使用蓝牙滑块5作为绝对目标角度，单位为度。
    float lastObservedAngle = Tuning::bluetoothSlider5;
    bool targetPending = false;

    while (true) {
        const float targetAngle = Tuning::bluetoothSlider5;
        if (targetAngle != lastObservedAngle) {
            lastObservedAngle = targetAngle;
            targetPending = true;
        }

        if (targetPending) {
            const ZdtStepperState state = ZdtStepper::getState();
            if (state.online && state.configured &&
                ZdtStepper::setAngle(targetAngle)) {
                targetPending = false;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1U));
    }
}

static void sendZdtStatus() {
    const ZdtStepperState state = ZdtStepper::getState();
    TypeCUart::send("ZDT online=");
    TypeCUart::sendInt(state.online ? 1 : 0);
    TypeCUart::send(" enabled=");
    TypeCUart::sendInt(state.enabled ? 1 : 0);
    TypeCUart::send(" configured=");
    TypeCUart::sendInt(state.configured ? 1 : 0);
    TypeCUart::send(" target=");
    TypeCUart::sendFloat(state.targetAngleDeg, 2);
    TypeCUart::send(" actual=");
    TypeCUart::sendFloat(state.actualAngleDeg, 2);
    TypeCUart::send(" error=");
    TypeCUart::send(" ");
    TypeCUart::send(zdtErrorText(state.lastError));
    TypeCUart::send(" frameErrors=");
    TypeCUart::sendInt(static_cast<int32_t>(state.frameErrorCount));
    TypeCUart::send(" rxOverflows=");
    TypeCUart::sendInt(static_cast<int32_t>(state.rxOverflowCount));
    TypeCUart::send(" ");
    sendZdtHexFrame("posTx=", state.lastPositionTxFrame,
                    state.lastPositionTxLength);
    TypeCUart::send(" posAck=");
    if (state.lastPositionResponse == 0xFFU) {
        TypeCUart::send("--");
    } else {
        static constexpr char kHex[] = "0123456789ABCDEF";
        char responseText[3] = {
            kHex[(state.lastPositionResponse >> 4U) & 0x0FU],
            kHex[state.lastPositionResponse & 0x0FU],
            '\0'
        };
        TypeCUart::send(responseText);
    }
    TypeCUart::send(" ");
    sendZdtHexFrame("tx=", state.lastTxFrame, state.lastTxLength);
    TypeCUart::send(" ");
    sendZdtHexFrame("rx=", state.lastRxFrame, state.lastRxLength);
    TypeCUart::sendLine("");
}

static bool zdtReady() {
    const ZdtStepperState state = ZdtStepper::getState();
    return state.online && state.configured;
}

[[noreturn]] void vZdtTestTask(void *pvParameters) {
    (void) pvParameters;

    bool previousKey3 = false;
    bool previousKey4 = false;
    uint8_t angleStep = 0U;
    TickType_t nextStatusTick = 0U;
    constexpr float kTestAngles[] = {1.0f, 0.0f, -1.0f, 0.0f};

    while (true) {
        const bool key3 = Key::isDown(KEY3);
        const bool key4 = Key::isDown(KEY4);

        if (key3 && !previousKey3) {
            if (zdtReady()) {
                ZdtStepper::setCurrentPositionZero();
                angleStep = 0U;
                TypeCUart::sendLine("ZDT_ZERO_REQUEST");
            } else {
                TypeCUart::sendLine("ZDT_ZERO_NOT_READY");
            }
        }

        if (key4 && !previousKey4) {
            if (zdtReady()) {
                const float targetAngle = kTestAngles[angleStep];
                ++angleStep;
                if (angleStep >= (sizeof(kTestAngles) / sizeof(kTestAngles[0]))) {
                    angleStep = 0U;
                }

                if (ZdtStepper::setAngle(targetAngle)) {
                    TypeCUart::send("ZDT_TARGET=");
                    TypeCUart::sendFloat(targetAngle, 2);
                    TypeCUart::sendLine("deg");
                } else {
                    TypeCUart::sendLine("ZDT_TARGET_REJECTED");
                }
            } else {
                TypeCUart::sendLine("ZDT_TARGET_NOT_READY");
            }
        }

        previousKey3 = key3;
        previousKey4 = key4;

        const TickType_t now = xTaskGetTickCount();
        if (now >= nextStatusTick) {
            sendZdtStatus();
            nextStatusTick = now + pdMS_TO_TICKS(500U);
        }

        vTaskDelay(pdMS_TO_TICKS(10U));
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












