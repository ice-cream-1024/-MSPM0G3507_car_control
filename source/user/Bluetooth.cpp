#include "Bluetooth.h"

#include <cstdlib>
#include <cstring>

namespace {
char rxBuffer[BLUETOOTH_RX_BUFFER_SIZE];
uint16_t rxIndex = 0;
bool receiving = false;
}

void Bluetooth::init()
{
    rxIndex = 0;
    receiving = false;

    uint8_t ch;
    while (DL_UART_receiveDataCheck(Bluetooth_INST, &ch)) {
        // 清掉上电前 FIFO 里可能残留的数据。
    }
}

void Bluetooth::inject()
{
}

void Bluetooth::send(const char *str)
{
    if (str == nullptr) {
        return;
    }

    send(reinterpret_cast<const uint8_t *>(str), static_cast<uint16_t>(std::strlen(str)));
}

void Bluetooth::send(const uint8_t *data, uint16_t len)
{
    if (data == nullptr) {
        return;
    }

    for (uint16_t i = 0; i < len; ++i) {
        DL_UART_transmitDataBlocking(Bluetooth_INST, data[i]);
    }
}

void Bluetooth::process()
{
    uint8_t ch;

    // 把当前串口 FIFO 里已有的数据全部读出来；没有数据时会立刻返回，不会阻塞任务。
    while (DL_UART_receiveDataCheck(Bluetooth_INST, &ch)) {
        if (ch == '[') {
            receiving = true;
            rxIndex = 0;
            continue;
        }

        // 没收到 '[' 之前的杂字符全部丢掉。
        if (!receiving) {
            continue;
        }

        if (ch == ']') {
            rxBuffer[rxIndex] = '\0';
            receiving = false;
            processPacket(rxBuffer);
            rxIndex = 0;
            continue;
        }

        if (rxIndex < BLUETOOTH_RX_BUFFER_SIZE - 1) {
            rxBuffer[rxIndex++] = static_cast<char>(ch);
        } else {
            // 包太长，丢弃这一包，等待下一次 '[' 重新开始。
            receiving = false;
            rxIndex = 0;
        }
    }
}

void Bluetooth::processPacket(char *packet)
{
    if (packet == nullptr) {
        return;
    }

    // 使用 strtok 解析逗号分隔的数据。
    // 手机发送 [key,1,up]，这里解析到的 tag 是 "key"。
    char *tag = std::strtok(packet, ",");

    if (tag != nullptr) {
        if (std::strcmp(tag, "key") == 0) {
            char *name = std::strtok(nullptr, ",");
            char *action = std::strtok(nullptr, ",");

            if (name && action) {
                if (std::strcmp(name, "1") == 0 && std::strcmp(action, "up") == 0) {
                    send("run\r\n"); // 串口回传，确认确实进入了按键1抬起处理。
                    // 在这里添加按键1抬起的处理代码。
                } else if (std::strcmp(name, "2") == 0 && std::strcmp(action, "down") == 0) {
                    send("stop\r\n"); // 串口回传，确认确实进入了按键2按下处理。
                    // 在这里添加按键2按下的处理代码。
                } else if (std::strcmp(name, "3") == 0 && std::strcmp(action, "up") == 0) {
                    send("key3\r\n");
                    // 在这里添加按键3抬起的处理代码。
                } else if (std::strcmp(name, "4") == 0 && std::strcmp(action, "up") == 0) {
                    send("key4\r\n");
                    // 在这里添加按键4抬起的处理代码。
                } else if (std::strcmp(name, "5") == 0 && std::strcmp(action, "up") == 0) {
                    send("key5\r\n");
                    // 在这里添加按键5抬起的处理代码。
                } else if (std::strcmp(name, "6") == 0 && std::strcmp(action, "up") == 0) {
                    send("key6\r\n");
                    // 在这里添加按键6抬起的处理代码。
                }
            }
        } else if (std::strcmp(tag, "slider") == 0) {
            char *name = std::strtok(nullptr, ",");
            char *value = std::strtok(nullptr, ",");

            if (name && value) {
                float sliderValue = static_cast<float>(std::atof(value));
                (void) sliderValue;

                if (std::strcmp(name, "1") == 0) {
                    send("slider1\r\n");
                    // 在这里添加滑块1处理代码，例如 SpeedPID.Target = sliderValue;
                } else if (std::strcmp(name, "2") == 0) {
                    send("slider2\r\n");
                    // 在这里添加滑块2处理代码。
                } else if (std::strcmp(name, "3") == 0) {
                    send("slider3\r\n");
                    // 在这里添加滑块3处理代码。
                } else if (std::strcmp(name, "4") == 0) {
                    send("slider4\r\n");
                    // 在这里添加滑块4处理代码。
                } else if (std::strcmp(name, "5") == 0) {
                    send("slider5\r\n");
                    // 在这里添加滑块5处理代码。
                }
            }
        } else if (std::strcmp(tag, "joystick") == 0) {
            char *lhText = std::strtok(nullptr, ",");
            char *lvText = std::strtok(nullptr, ",");
            char *rhText = std::strtok(nullptr, ",");
            char *rvText = std::strtok(nullptr, ",");

            if (lhText && lvText && rhText && rvText) {
                int lh = std::atoi(lhText);
                float lv = static_cast<float>(std::atof(lvText));
                int rh = std::atoi(rhText);
                int rv = std::atoi(rvText);
                (void) lh;
                (void) lv;
                (void) rh;
                (void) rv;

                send("joystick\r\n");
                // 在这里添加摇杆处理代码，例如 AnglePID.Target = lv / 10.0f; DifPWM = rh / 2;
            }
        }
    }
}