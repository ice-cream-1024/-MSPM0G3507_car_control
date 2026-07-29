# ZDT X42S 串口步进电机模块实现规范

> 本文用于指导 AI 在 `E:\TI\TiSmartCar` 中正确实现张大头 ZDT X42S 二代闭环步进电机模块。
> 目标用途是 2026 年电赛 H 题的平衡横梁执行机构。
> 本文是实现约束，不代表已经完成代码修改或硬件验证。

## 1. 开始实现前必须做的检查

AI 在修改代码前必须先完成以下检查并向用户汇报结果：

1. 执行 `git status --short --branch`，确认当前分支、提交和未提交修改。
2. 不得切换分支、丢弃、覆盖或暂存与本模块无关的用户修改。
3. 检查 `mspm0.syscfg` 中 UART 实例、引脚和波特率，不能只根据本文假设。
4. 检查 PB15、PB16 是否仍未被其他模块使用。
5. 确认电机安装的是 TTL 串口通信小板，而不是 RS485、RS232 或 CAN 小板。
6. 确认电机固件不低于 V2.0.0；快速位置模式从 V2.0.0 开始支持。
7. 在修改 `mspm0.syscfg`、初始化流程或任务结构前，先向用户说明准备修改的文件和原因，得到确认后再修改。

当前工程在本文编写时的串口分配如下，但实现前仍须重新核对：

| 外设 | 当前名称 | 引脚 | 波特率 | 当前用途 |
|---|---|---|---:|---|
| UART0 | PRINTF | PA10 TX / PA11 RX | 115200 | 板载 Type-C |
| UART1 | Bluetooth | PB6 TX / PB7 RX | 9600 | 蓝牙 |
| UART2 | IMU | PB15 TX / PB16 RX | 115200 | 用户代码未使用，IMU 实际走 I2C |
| UART3 | HOST | PB12 TX / PB13 RX | 115200 | 暂未使用，建议留给 K230 |

推荐将 UART2 改名为 `ZDT_MOTOR`，保持：

```text
UART2_TX = PB15
UART2_RX = PB16
Baud     = 115200
Format   = 8N1
```

不得手工修改生成文件：

```text
ti_msp_dl_config.c
ti_msp_dl_config.h
```

应在 SysConfig 中修改 `mspm0.syscfg`，保存并运行生成脚本。

## 2. 资料来源与优先级

实现时以用户本地资料为准：

```text
D:\下载\ZDT_XS系列第二代闭环步进电机资料\
ZDT_XS系列第二代闭环步进电机资料\
```

关键资料：

```text
3. 说明书\ZDT_X42S第二代闭环步进电机用户手册V1.0.5_260527.pdf
6. 固件更新教程\ZDT_X42S固件更新记录_260606.txt
12.例程_树莓派Python\树莓派Python_串口通讯控制.py
```

注意：

- Python 例程包含普通 `0xFD` 位置命令，但没有完整体现 V2.0.0 新增的快速位置模式。
- X42S V2.0.0 及以上固件的位置控制使用快速位置模式：先用 `0xF1` 配置速度/加速度，再用 `0xFC` 发送本次相对脉冲数。
- 默认使用 Emm 固件和固定 `0x6B` 校验协议，不使用 Modbus RTU。

## 3. 硬件接线

仅当电机使用 TTL 串口小板时，才允许直接连接 MSPM0：

```text
MSPM0 PB15 / UART2_TX  -> X42S RX
MSPM0 PB16 / UART2_RX  <- X42S TX
MSPM0 GND              -> X42S GND
```

动力供电要求：

- X42S 动力电源必须按照电机铭牌和用户手册单独供电。
- 不得使用 MSPM0 的 3.3V 给电机动力部分供电。
- MSPM0 与 X42S 必须共地。
- 电机电源入口附近应配置合适的储能和去耦电容。
- 第一次上电必须让电机空载或脱开横梁连杆。

通信板识别：

```text
出现 TX/RX：通常为 TTL 串口版本，可按上述方式连接。
出现 A/B：RS485 版本，必须增加 RS485 收发器。
出现 CANH/CANL：CAN 版本，不能连接 UART。
```

如果无法确认通信板类型，AI 必须要求用户提供清晰照片或端子丝印，不能猜测接线。

## 4. 电机菜单配置

首次调试前，在电机屏幕或厂家上位机中确认：

```text
Firmware   >= V2.0.0
P_Serial   = UART_FUN
UartBaud   = 115200
ID_Addr    = 1
Checksum   = 0x6B
Response   = Receive
MStep      = 16
```

调试阶段使用 `Response = Receive`，便于确认电机是否收到命令。

正式运行阶段可以改为：

```text
Response = None
```

这样控制命令不会每 20ms 返回确认包。读取参数命令仍需按照手册处理返回数据。

不得由 AI 擅自修改电机内部 PID、电流上限、堵转保护和最大力矩参数。需要修改时必须先说明原因并得到用户确认。

## 5. 软件模块职责

新增底层模块：

```text
include/user/ZdtStepper.h
source/user/ZdtStepper.cpp
```

`ZdtStepper` 只负责：

- 串口二进制命令编码与发送。
- 串口接收缓冲和返回帧解析。
- 电机使能、停止和当前位置清零。
- 快速位置模式参数配置。
- 横梁角度到电机 `0.1°` 位置单位的转换。
- 保存通信状态、实际角度和最后一次错误。

`ZdtStepper` 不负责：

- 小球视觉识别。
- 小球位置 PID。
- 小车循迹。
- 底盘左右电机控制。
- 决定横梁应该倾斜多少度。

正确的控制关系是：

```text
K230 输出小球位置
        ↓
BallController 计算目标横梁角度
        ↓
ZdtStepper::setAngle(targetAngle)
        ↓
X42S 内部 FOC 位置闭环
```

不得在 MSPM0 上再为 X42S 写一套电机位置 PID。MSPM0 的小球 PID 输出是横梁目标角度，X42S 自己负责把电机转到该角度。

## 6. 推荐的公开接口

接口应保持小而完整，不向调用者暴露功能码、帧数组和脉冲换算。

```cpp
#ifndef ZDT_STEPPER_H
#define ZDT_STEPPER_H

#include <cstdint>
#include "Base.h"

enum class ZdtStepperError : uint8_t {
    None,
    Timeout,
    ParameterError,
    FrameError,
    MotorProtection,
    NotConfigured
};

struct ZdtStepperState {
    bool online;
    bool enabled;
    bool configured;
    float targetAngleDeg;
    float actualAngleDeg;
    ZdtStepperError lastError;
};

class ZdtStepper : public Base {
public:
    // 初始化软件状态和串口接收，不允许在 init() 中让电机转动。
    static void init();

    // 处理接收数据、超时和待发送目标；由步进电机任务周期调用。
    static void inject();

    // 使能或失能电机。
    static bool enable(bool enabled);

    // 仅在横梁已经处于已知水平位置时，将当前位置设为坐标零点。
    static bool setCurrentPositionZero();

    // 配置 Emm 快速位置模式。上电后至少成功调用一次。
    static bool configureFastPosition(uint16_t speedRpm, uint8_t acceleration);

    // 设置横梁绝对目标角度，单位为度。
    // 该函数只更新最新目标，不应长时间阻塞调用任务。
    static bool setAngle(float angleDeg);

    // 请求读取电机编码器实际位置角度。
    static bool requestActualAngle();

    // 立即停止电机。
    static bool stop();

    // 获取模块当前状态快照。
    static ZdtStepperState getState();
};

#endif
```

接口名称可以根据现有代码风格微调，但以下约束不能改变：

- 上层只传角度，不传协议位置单位。
- 上层不直接拼串口帧。
- `init()` 不产生运动。
- `setAngle()` 表示相对横梁水平零点的绝对角度。
- 协议错误必须能从状态中观察，不能静默忽略。

## 7. 参数放置

用户需要调整的参数统一放在：

```text
include/user/TuningConfig.h
```

建议增加：

```cpp
// X42S 串口与机械参数
#define ZDT_STEPPER_ADDRESS             0x01U
#define ZDT_STEPPER_MICROSTEP           16U
#define ZDT_STEPPER_FULL_STEPS          200U
#define ZDT_STEPPER_SPEED_RPM           30U
#define ZDT_STEPPER_ACCELERATION        100U

// 电机角度 = 横梁角度 * 传动比 * 方向符号 + 零点偏移。
#define ZDT_BEAM_TRANSMISSION_RATIO     1.0f
#define ZDT_BEAM_DIRECTION_SIGN         1.0f
#define ZDT_BEAM_ZERO_OFFSET_DEG        0.0f
```

协议功能码、返回码和固定帧尾属于实现细节，应放在 `ZdtStepper.cpp` 的匿名命名空间内：

```cpp
constexpr uint8_t CMD_ENABLE = 0xF3U;
constexpr uint8_t CMD_FAST_CONFIG = 0xF1U;
constexpr uint8_t CMD_FAST_POSITION = 0xFCU;
constexpr uint8_t CMD_STOP = 0xFEU;
constexpr uint8_t CMD_READ_POSITION = 0x36U;
constexpr uint8_t CHECK_BYTE = 0x6BU;
```

不得自行猜测横梁最大、最小安全角度。机械结构完成后，由用户测量并确认安全范围，再增加明确的物理保护参数。

## 8. Emm 串口协议

所有命令均为二进制数据，不是 ASCII 文本。不得使用 `strtok()`、字符串拼接或 `printf()` 发送控制帧。

### 8.1 使能控制

```text
[地址] [F3] [AB] [使能] [同步] [6B]
```

地址 1、使能、立即执行：

```text
01 F3 AB 01 00 6B
```

失能：

```text
01 F3 AB 00 00 6B
```

### 8.2 将当前位置清零

只有横梁已经机械调平时才能发送：

```text
01 0A 6D 6B
```

禁止每次上电无条件自动清零。单片机上电时并不知道横梁是否水平，无条件清零会把错误姿态当成零点。

正式装车后应采用以下方案之一：

1. 增加机械限位或原点传感器，回零后再设置水平零点。
2. 采用可靠机械定位，上电前保证横梁处于水平位置。
3. 调试阶段由用户手动调平，然后通过按键或调试命令执行清零。

### 8.3 快速位置模式初始化

固件必须不低于 V2.0.0。

帧格式：

```text
[地址] [F1] [速度高] [速度低] [加速度] [运动模式] [同步] [6B]
```

本项目的 `FC` 实现使用相对位置模式。软件层虽然保存横梁的绝对目标角度，但发送给电机时必须把目标角度转换成“相对上一次已发送目标的脉冲增量”，因此 F1 必须选择相对位置模式：

```text
运动模式 = 00
同步标志 = 00
```

示例：地址 1、30 RPM、加速度 100、相对位置、立即执行：

```text
01 F1 00 1E 64 00 00 6B
```

快速位置参数在上电后配置一次即可。电机重启、通信恢复或参数变化后必须重新配置。

### 8.4 快速位置模式

帧格式：

```text
[地址] [FC] [脉冲3] [脉冲2] [脉冲1] [脉冲0] [6B]
```

其中：

- `脉冲`：有符号 `int32_t`，大端序编码；正数和负数分别表示两个方向的相对运动。
- `0xFC` 本身不携带绝对角度，也不携带速度参数；速度和加速度由前面的 `0xF1` 配置决定。

软件层仍然保存一个绝对目标角度，但发送时必须计算“本次目标脉冲 - 上次已发送目标脉冲”的差值：

```cpp
const float motorAngleDeg =
    angleDeg * ZDT_BEAM_TRANSMISSION_RATIO *
    ZDT_BEAM_DIRECTION_SIGN +
    ZDT_BEAM_ZERO_OFFSET_DEG;

constexpr int32_t pulsesPerRevolution =
    ZDT_STEPPER_FULL_STEPS * ZDT_STEPPER_MICROSTEP;

const int32_t targetPulse = roundToInt(
    motorAngleDeg * pulsesPerRevolution / 360.0f);
const int32_t deltaPulse = targetPulse - lastSentTargetPulse;
```

必须对正负数分别四舍五入，不能简单截断。当前项目按 `200` 步/转、`16` 细分计算，即 `3200` 脉冲/转。示例：

```text
+2°         -> 约 +18 脉冲
-2°         -> 约 -18 脉冲
38° -> 40°  -> 发送约 +18 脉冲
40° -> 38°  -> 发送约 -18 脉冲
```

打包示例：

```cpp
frame[0] = ZDT_STEPPER_ADDRESS;
frame[1] = 0xFCU;
frame[2] = static_cast<uint8_t>(deltaPulse >> 24U);
frame[3] = static_cast<uint8_t>(deltaPulse >> 16U);
frame[4] = static_cast<uint8_t>(deltaPulse >> 8U);
frame[5] = static_cast<uint8_t>(deltaPulse);
frame[6] = 0x6BU;
```

`0xFC` 是相对脉冲命令，因此不能把绝对目标脉冲直接放进帧中，否则每次更新都会重复转动一整段距离。软件必须维护 `lastSentTargetPulse`，只发送目标差值；目标不变时不重复发送。

### 8.5 立即停止

```text
01 FE 98 00 6B
```

停止命令只停止当前运动，不等同于失能。是否随后失能应由上层安全状态机决定。

### 8.6 读取实际位置

请求：

```text
01 36 6B
```

厂家示例中的返回数据结构为：

```text
[地址] [36] [符号] [位置3] [位置2] [位置1] [位置0] [6B]
```

实时位置角度换算：

```cpp
// Emm固件的0x36返回编码器角度计数，65536计数对应一圈。
actualAngleDeg = rawPosition * 360.0f / 65536.0f;

if (sign != 0U) {
    actualAngleDeg = -actualAngleDeg;
}
```

读取实际角度主要用于通信自检、机械检查和故障诊断，不需要在每个 20ms 小球控制周期都读取。

### 8.7 返回码

控制命令常见返回帧：

```text
[地址] [原功能码] [返回码] [6B]
```

返回码：

| 返回码 | 含义 |
|---:|---|
| `0x02` | 命令接收正确 |
| `0x9F` | 动作执行完成或电机到位 |
| `0xE2` | 参数错误、条件不满足或电机处于保护状态 |
| `0xEE` | 命令格式错误 |

`0x9F` 不是错误。解析器必须区分“接收成功”和“运动完成”。

## 9. FreeRTOS 任务与非阻塞要求

推荐新增独立任务：

```cpp
[[noreturn]] void vZdtStepperTask(void *pvParameters);
```

建议初始参数：

```text
周期      20ms
优先级    2
栈大小    192 或根据栈水位实测调整
```

任务职责：

1. 调用 `ZdtStepper::inject()` 处理串口接收和通信状态。
2. 取出最新横梁目标角度。
3. 只发送最新目标，旧目标可以被覆盖，不能堆积成很长的发送队列。
4. 定期但低频请求实际电机角度，例如 100ms 或更慢。
5. 检测通信超时并更新状态，不得在超时后无限阻塞。

推荐使用长度为 1 的 FreeRTOS 队列配合 `xQueueOverwrite()` 保存最新角度。这样视觉或控制任务即使更新更快，也不会让旧位置命令排队。

禁止：

- 在 UART 中断里调用阻塞发送。
- 在高优先级控制任务里连续逐字节忙等发送长帧。
- 使用 `delay_ms()` 或空循环阻塞 FreeRTOS 任务。
- 在任务循环中使用 `malloc()`、`new` 或动态增长容器。
- 因为没有收到返回包而永久等待。

115200 波特率发送 7 字节约占用 0.61ms。初次验证可使用现有 DriverLib 阻塞发送，但只能发送短帧且必须有超时设计。最终比赛版本优先改为 UART TX FIFO 中断或 DMA。

## 10. 串口接收实现

UART RX 中断只做两件事：

1. 从 RX FIFO 读出字节。
2. 将字节写入固定长度环形缓冲区。

中断中不得：

- 解析完整协议。
- 发送调试文本。
- 调用 FreeRTOS 阻塞函数。
- 执行浮点计算。

任务中的解析器应：

1. 根据地址和功能码寻找帧头。
2. 根据功能码确定预期长度。
3. 检查最后一个字节是否为 `0x6B`。
4. 遇到错误字节时逐字节重新同步，不能清空所有后续有效数据。
5. 记录最后一次有效返回时间。
6. 区分 ACK、到位返回、位置返回和错误返回。

不得用“超过 100ms 没有新字节就认为一帧结束”的 Python 示例逻辑直接移植。MCU 应根据固定帧结构解析，否则高频控制时容易粘包或拆包。

## 11. 初始化顺序

模块接入现有统一初始化流程，但初始化不能让机构运动。

推荐顺序：

```text
1. SYSCFG_DL_init()
2. ZdtStepper::init()
3. 创建 ZdtStepperTask
4. 调度器运行后，由任务发送使能命令
5. 确认 ACK
6. 发送快速位置模式参数
7. 确认 ACK
8. 用户确认横梁已水平后，执行当前位置清零
9. 从 0°、+1°、-1° 开始空载测试
```

禁止把以下动作直接塞进 `initUserModules()` 并自动执行：

- 自动清零。
- 自动转到测试角度。
- 自动碰撞回零。
- 自动高速度运行。

## 12. 与小球控制器的调用关系

上层控制任务只需要：

```cpp
const float beamAngle = BallController::update(
    targetBallPosition,
    actualBallPosition,
    ballVelocity,
    0.020f);

ZdtStepper::setAngle(beamAngle);
```

其中：

```text
BallController 输入：目标小球位置、实际小球位置、小球速度、周期
BallController 输出：横梁目标角度
ZdtStepper 输入：横梁目标角度
X42S 输出：实际机械角度
```

禁止把小球位置 PID 输出直接当成脉冲数。PID 输出的物理单位必须明确为“横梁角度（度）”。

## 13. 机械传动与方向

模块必须集中处理：

```text
横梁角度
  × 传动比
  × 电机方向符号
  + 机械零点偏移
  = 电机绝对目标角度
```

不要在 `main.cpp`、小球 PID 和串口模块中分别取反。方向只允许在一个位置配置：

```cpp
#define ZDT_BEAM_DIRECTION_SIGN 1.0f
```

如果实测正方向反了，改成：

```cpp
#define ZDT_BEAM_DIRECTION_SIGN -1.0f
```

如果使用曲柄连杆，横梁角度和电机角度可能不是严格线性关系。初期小角度可使用传动比近似，后续应根据机械几何增加集中换算函数，不能把补偿散落到控制任务中。

## 14. 故障处理

至少处理以下状态：

```text
未配置快速位置模式
串口无返回
返回参数错误 0xE2
返回格式错误 0xEE
电机离线
目标位置长期无法到达
视觉数据超时
```

推荐安全行为：

- 视觉数据短时丢失：保持最后目标或缓慢回到水平，具体策略由上层状态机决定。
- 视觉数据长时间丢失：横梁回到水平位置。
- X42S 通信异常：停止发送运动目标，记录错误。
- 系统急停：先发送立即停止，再根据需要失能。

不得在底层模块里擅自让底盘电机停车。底盘与横梁的联动安全策略属于比赛状态机。

## 15. 分阶段测试流程

### 阶段 A：只测试串口

1. 电机空载，连杆断开。
2. 设置 `Response = Receive`。
3. 发送使能命令。
4. 必须收到 `01 F3 02 6B` 或手册规定的正确 ACK。
5. 发送快速位置配置命令。
6. 必须收到 `01 F1 02 6B`。
7. 不允许在没有 ACK 时继续发送运动命令。

### 阶段 B：空载小角度

1. 手动确认当前位置为机械零点。
2. 发送当前位置清零。
3. 依次测试 `0°、+1°、0°、-1°、0°`。
4. 读取实际位置，检查方向、比例和回零误差。
5. 再测试 `+3°、-3°、+5°、-5°`。

当前工程的临时测试任务约定：

```text
KEY3：将当前位置设置为零点
KEY4：依次测试 +1°、0°、-1°、0°
Type-C：每500ms输出 online、enabled、configured、target、actual和error
```

KEY3 只能在横梁已经机械调平时按下。KEY4 只有在 Type-C 状态显示
`online=1 configured=1` 后才允许使用。

第一次测试建议：

```text
速度       30 RPM
加速度     100
运动模式   相对位置
```

### 阶段 C：连接机械结构

1. 断电后安装连杆。
2. 用户测量并确认机械安全角度范围。
3. 从 `±1°` 开始测试。
4. 检查连杆是否存在卡死、反向、间隙和非线性。
5. 观察电机温度、电源电流和横梁振动。

### 阶段 D：接入小球控制

1. 小车静止。
2. 先让目标位置固定在管道中心。
3. 小球 PID 只使用较小输出角度。
4. 验证小球能回到中心后，再测试 `+5cm` 和 `-5cm`。
5. 最后才允许底盘循迹与横梁控制同时运行。

## 16. 编译与检查

当前 CMake 使用：

```cmake
file(
    GLOB_RECURSE SOURCE_FILES
    ${CMAKE_SOURCE_DIR}/source/*.c
    ${CMAKE_SOURCE_DIR}/source/*.cpp
)
```

新增 `source/user/ZdtStepper.cpp` 后会被工程收集，但必须 Reload CMake。

完成实现后至少执行：

```text
1. 运行 SysConfig 生成，必须为 0 error。
2. Reload CMake Project。
3. 编译 TiSmartCar.elf。
4. 检查没有新增未定义引用或重复 IRQ Handler。
5. 检查 FLASH/SRAM 使用量。
6. 向用户报告编译日志中的警告，不能只说“编译成功”。
```

没有用户确认时，AI 不得自行烧录和驱动电机。

## 17. 禁止事项

AI 实现时禁止：

1. 手工修改 `ti_msp_dl_config.c/.h`。
2. 占用 UART0，导致板载 Type-C 调试失效。
3. 占用 UART1，导致蓝牙失效。
4. 未重新核对就占用预留给 K230 的 UART3。
5. 把二进制协议当文本协议处理。
6. 在 `main.cpp` 中直接拼 `0xF1`、`0xFC` 帧。
7. 把绝对目标脉冲直接当作 `0xFC` 的相对脉冲发送。
8. 上电无条件清零。
9. 在初始化函数中让电机运动。
10. 在高优先级任务里永久阻塞等待串口返回。
11. 为 X42S 再写一层 MSPM0 电机位置 PID。
12. 擅自加入未经用户确认的横梁角度限幅。
13. 删除或关闭蓝牙、Type-C、IMU、循迹等现有功能来“解决”冲突。
14. 修改用户现有 PID 参数或无关控制逻辑。
15. 在未接收到正确 ACK 时继续扩大测试角度。

## 18. AI 完成标准

只有同时满足以下条件，AI 才能说模块“实现完成”：

```text
[ ] 已确认通信小板类型和电气接线
[ ] 已确认固件版本 >= V2.0.0
[ ] SysConfig 生成 0 error
[ ] UART2 引脚和波特率正确
[ ] ZdtStepper.h 接口具有完整中文注释
[ ] ZdtStepper.cpp 隐藏所有协议细节
[ ] 使用 F1 + FC 快速位置模式
[ ] FC 发送目标差值脉冲，而不是绝对脉冲
[ ] RX 使用固定缓冲区和确定性状态机
[ ] FreeRTOS 任务不会堆积旧角度命令
[ ] init() 不产生运动
[ ] 编译成功
[ ] 已报告所有构建警告
[ ] 用户实际收到正确 ACK
[ ] 空载 ±1° 测试方向和比例正确
[ ] 实际位置读取与目标位置基本一致
```

如果只完成代码和编译、尚未接电机验证，应明确报告：

```text
“软件实现和编译已完成，硬件串口、方向、零点和实际运动尚未验证。”
```
