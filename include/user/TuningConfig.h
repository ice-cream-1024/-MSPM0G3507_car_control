#ifndef TISMARTCAR_TUNING_CONFIG_H
#define TISMARTCAR_TUNING_CONFIG_H

#include <stdint.h>

/*
 * 调车参数集中放在这里。
 * 只改这些宏，不要到 Pid.c / Tracker.cpp / MotorControl.cpp 里到处找数字。
 */

/* 基础速度：主循环调用 MotorControl::straightByEncoder / lineTrack 时可直接用。 */
#define CAR_BASE_SPEED                         30.0f

/* 左右轮编码器速度 PID：目标速度 -> PWM。 */
#define ENCODER_LEFT_PID_KP                    45.0
#define ENCODER_LEFT_PID_KI                    1.95
#define ENCODER_LEFT_PID_KD                    0.0

#define ENCODER_RIGHT_FORWARD_PID_KP           30.0
#define ENCODER_RIGHT_FORWARD_PID_KI           1.90
#define ENCODER_RIGHT_FORWARD_PID_KD           0.0

#define ENCODER_RIGHT_REVERSE_PID_KP           5.0
#define ENCODER_RIGHT_REVERSE_PID_KI           0.1
#define ENCODER_RIGHT_REVERSE_PID_KD           3
/* 速度 PID 允许积分累计的最大误差范围。 */
#define ENCODER_LEFT_SPEED_PID_INTEGRAL_ENABLE_ERROR   100.0
#define ENCODER_RIGHT_SPEED_PID_INTEGRAL_ENABLE_ERROR  200.0

/* 八路循迹 PID：循迹误差 -> 左右目标速度差 diff。 */
#define TRACKER_PID_KP                         37.0
#define TRACKER_PID_KI                         0.0
#define TRACKER_PID_KD                         1.4

/* H题1号循迹 PID：空车循迹。 */
#define H_TRACK_PID_1_KP                       95.0
#define H_TRACK_PID_1_KI                       0.0
#define H_TRACK_PID_1_KD                       2.9

/* H题2号循迹 PID：带小球循迹。 */
#define H_TRACK_PID_2_KP                       30.0
#define H_TRACK_PID_2_KI                       0.0
#define H_TRACK_PID_2_KD                       1.5

/* 问题2：单车循迹一圈目标，保留当前分支的左右轮目标脉冲。 */
#define H_TRACK_LEFT_DISTANCE_TARGET           11072LL
#define H_TRACK_RIGHT_DISTANCE_TARGET          8248LL

/* 问题2专用：接近目标后的减速和自动找线参数。 */
#define H_TRACK_SINGLE_CONTROL_PERIOD_MS       10U
#define H_TRACK_SINGLE_STOP_RAMP_TIME_MS      4000U
#define H_TRACK_SINGLE_MARKER_MIN_PROGRESS     0.95
#define H_TRACK_SINGLE_MARKER_CONFIRM_COUNT    3U
#define H_TRACK_SINGLE_SEARCH_SPEED            150.0f
#define H_TRACK_SINGLE_SEARCH_RANGE            400LL
#define H_TRACK_SINGLE_SEARCH_PERIOD_MS        10U

/* 问题4：A到B带小球行驶的独立目标脉冲。 */
#define H_TRACK_BALL_LEFT_DISTANCE_TARGET     2215LL
#define H_TRACK_BALL_RIGHT_DISTANCE_TARGET    2215LL

/* H题带小球循迹的速度斜坡参数。 */
/* 从0加速到目标速度所需时间，单位：毫秒。 */
#define H_TRACK_BALL_START_RAMP_TIME_MS       4000U
/* 从目标速度减速到0所需时间，单位：毫秒。 */
#define H_TRACK_BALL_STOP_RAMP_TIME_MS        5000U
/* 带小球控制任务的调用周期，单位：毫秒。 */
#define H_TRACK_BALL_CONTROL_PERIOD_MS        10U
/* 到达目标脉冲附近后，允许直接结束的误差范围。 */
#define H_TRACK_BALL_STOP_TOLERANCE           30LL
/* 正常减速过慢时保留的最低爬行速度，单位：pps。 */
#define H_TRACK_BALL_MIN_CREEP_SPEED         30.0f

/* 八路循迹从左到右的权重。当前硬件高电平表示黑线。 */
#define TRACKER_WEIGHT_1                       7.0f
#define TRACKER_WEIGHT_2                       5.0f
#define TRACKER_WEIGHT_3                       3.0f
#define TRACKER_WEIGHT_4                       1.0f
#define TRACKER_WEIGHT_5                      -1.0f
#define TRACKER_WEIGHT_6                      -3.0f
#define TRACKER_WEIGHT_7                      -5.0f
#define TRACKER_WEIGHT_8                      -7.0f

/* 指定角度转向 / 指定角度直行的 yaw 角度 PID。 */
#define ANGLE_PID_KP                           30.0
#define ANGLE_PID_KI                           0.0
#define ANGLE_PID_KD                           1.5

/* 固定角度直行专用 yaw 角度 PID初值，运行时由滑块1/2/3覆盖。 */
#define STRAIGHT_ANGLE_PID_KP                  35.0
#define STRAIGHT_ANGLE_PID_KI                  0.0
#define STRAIGHT_ANGLE_PID_KD                  0.15

/* 角度控制方向。实车如果角度修正方向反了，把 ANGLE_CONTROL_SIGN 改成 -1.0f。 */
#define ANGLE_TURN_FINISH_ERROR_DEG            1.0f
#define ANGLE_CONTROL_SIGN                     1.0f

/* 预留：以后做角速度内环时再调。 */
#define GYRO_RATE_PID_KP                       0.0
#define GYRO_RATE_PID_KI                       0.0
#define GYRO_RATE_PID_KD                       0.0

/* 超声波避障阈值，单位 cm。当前 Ultrasonic 只负责测距，控制逻辑后面再接。 */
#define ULTRASONIC_STOP_DISTANCE_CM            15.0f

/* ZDT X42S 串口步进电机参数。实际接入前必须确认通信板、固件和电机菜单配置。 */
#define ZDT_STEPPER_ADDRESS                    0x01U
#define ZDT_STEPPER_MICROSTEP                  16U
#define ZDT_STEPPER_FULL_STEPS                 200U
#define ZDT_STEPPER_SPEED_RPM                  30U
#define ZDT_STEPPER_ACCELERATION               100U

/* 横梁角度到电机角度的机械换算，只在一个地方处理方向和传动比。 */
#define ZDT_BEAM_TRANSMISSION_RATIO            1.0f
#define ZDT_BEAM_DIRECTION_SIGN                1.0f
#define ZDT_BEAM_ZERO_OFFSET_DEG               0.0f

#ifdef __cplusplus
namespace Tuning {

/* T2停止原因，由调试任务异步发送到蓝牙，避免控制任务阻塞串口。 */
enum class HTrackStopReason : uint8_t {
    None = 0,
    Key = 1,
    Marker345 = 2,
    Marker456 = 3,
    Marker3456 = 4,
    Encoder = 5,
    AlignTimeout = 6,
};

inline volatile HTrackStopReason hTrackStopReason = HTrackStopReason::None;
inline volatile HTrackStopReason hTrackAlignmentStartReason = HTrackStopReason::None;

/* 来自蓝牙包 [slider,1,数值]：当前H题测试为左轮目标脉冲偏移量。 */
inline float bluetoothSlider1 = 0.0f;

/* 来自蓝牙包 [slider,2,数值]：当前H题测试为右轮目标脉冲偏移量。 */
inline float bluetoothSlider2 = 0.0f;

/* 来自蓝牙包 [slider,3,数值]：T2停止减速时间，单位：秒。 */
inline float bluetoothSlider3 =
    static_cast<float>(H_TRACK_SINGLE_STOP_RAMP_TIME_MS) / 1000.0f;

/* 来自蓝牙包 [slider,4,数值]：相对角度直行目标速度，单位：脉冲/秒 pps。 */
inline float bluetoothSlider4 = 0.0f;

/* 来自蓝牙包 [slider,5,数值]：相对角度，正数右转，负数左转，单位：度。 */
inline float bluetoothSlider5 = 0.0f;

/* 来自蓝牙包 [slider,6,数值]：只保存数值本身。 */
inline float bluetoothSlider6 = 0.0f;

/* 来自蓝牙包 [slider,7,数值]：只保存数值本身。 */
inline float bluetoothSlider7 = 0.0f;

/* 来自蓝牙包 [slider,8,数值]：只保存数值本身。 */
inline float bluetoothSlider8 = 0.0f;

/* 来自蓝牙包 [slider,9,数值]：只保存数值本身。 */
inline float bluetoothSlider9 = 0.0f;

/* 来自蓝牙包 [joystick,lh,lv,rh,rv] 的 lh：你的约定里 lh 是差速。 */
inline float bluetoothJoystickDiff = 0.0f;

/* 来自蓝牙包 [joystick,lh,lv,rh,rv] 的 lv：你的约定里 lv 是速度。 */
inline float bluetoothJoystickSpeed = 0.0f;

/* 来自蓝牙包 [joystick,lh,lv,rh,rv] 的 rh：当前只保存，不参与控制。 */
inline float bluetoothJoystickRh = 0.0f;

/* 来自蓝牙包 [joystick,lh,lv,rh,rv] 的 rv：当前只保存，不参与控制。 */
inline float bluetoothJoystickRv = 0.0f;

/* 蓝牙 [key,1,up]：HTrackTask手动开始一圈测量的请求。 */
inline volatile bool hTrackStartRequest = false;

/* 蓝牙 [key,2,up]：HTrackTask手动结束当前一圈测量的请求。 */
inline volatile bool hTrackStopRequest = false;

/* 速度闭环绘图缓存：[plot,左目标,左实际,右目标,右实际] 使用。 */
inline float speedPlotLeftTarget = 0.0f;
inline float speedPlotLeftActual = 0.0f;
inline float speedPlotLeftPwm = 0.0f;
inline float speedPlotRightTarget = 0.0f;
inline float speedPlotRightActual = 0.0f;
inline float speedPlotRightPwm = 0.0f;

/* 遥控/循迹混合控制绘图缓存：模式、循迹误差、循迹差速。 */
inline float trackerMode = 0.0f;
inline float trackerError = 0.0f;
inline float trackerDiff = 0.0f;

} // namespace Tuning
#endif

#endif /* TISMARTCAR_TUNING_CONFIG_H */

