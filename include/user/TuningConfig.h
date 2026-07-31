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

/* 平衡钢珠位置 PID：位置误差 -> 水管目标角度，单位：度。 */
#define BALL_BALANCE_TARGET_X_MM              -1.2f
#define BALL_BALANCE_POSITION_PID_KP_DEG_PER_CM       0.3f
#define BALL_BALANCE_POSITION_PID_KI_DEG_PER_CM       0.1f
#define BALL_BALANCE_POSITION_PID_KD_DEG_PER_CM       0.0f

/* 条件积分只在目标附近且小球速度较低时生效。 */
#define BALL_BALANCE_INTEGRAL_ENABLE_ERROR_MM         30.0f
#define BALL_BALANCE_INTEGRAL_ENABLE_SPEED_MM_PER_S   20.0f
#define BALL_BALANCE_INTEGRAL_OUTPUT_LIMIT_DEG         2.0f
#define BALL_BALANCE_CONTROL_PERIOD_S                 0.020f

/* 平衡钢珠速度 PID：小球速度 -> 水管目标角度，单位：度。 */
/* 速度为正时输出也为正，保持当前已经验证过的纠偏方向。 */
#define BALL_BALANCE_VELOCITY_PID_KP_DEG_PER_CM_S     1.0f
#define BALL_BALANCE_VELOCITY_PID_KI_DEG_PER_CM_S     0.0f
#define BALL_BALANCE_VELOCITY_PID_KD_DEG_PER_CM_S     0.0f

/* 接近目标时的提前刹车参数。 */
/* 估计小球可用减速度，单位：mm/s^2；只用于估算提前刹车距离。 */
#define BALL_BALANCE_BRAKE_DECEL_MM_PER_S2            150.0f
/* 刹车距离之外的安全余量，单位：mm。 */
#define BALL_BALANCE_BRAKE_MARGIN_MM                 20.0f
/* 刹车区域内速度反馈的最大放大倍数。 */
#define BALL_BALANCE_BRAKE_VELOCITY_GAIN_SCALE        9.0f
/* 刹车增益从普通值过渡到最大值的距离，单位：mm。 */
#define BALL_BALANCE_BRAKE_TRANSITION_MM             25.0f
/* 预计停止位置进入该窗口后，快速撤销额外刹车增益，单位：mm。 */
#define BALL_BALANCE_RETURN_WINDOW_MM                 8.0f

/* 小球轨迹测试：0mm -> +50mm -> -50mm。 */
#define BALL_TRAJECTORY_POSITIVE_TARGET_MM            50.0f
#define BALL_TRAJECTORY_NEGATIVE_TARGET_MM           -50.0f
/* 两段平滑轨迹的时间，单位ms；总时间需小于题目要求的5s。 */
#define BALL_TRAJECTORY_POSITIVE_TIME_MS             1500U
#define BALL_TRAJECTORY_REVERSE_TIME_MS              2000U
#define BALL_TRAJECTORY_MAX_TIME_MS                  4800U
/* 最终位置和速度判定。 */
#define BALL_TRAJECTORY_POSITION_TOLERANCE_MM         3.0f
#define BALL_TRAJECTORY_FINISH_SPEED_TOLERANCE_MM_PER_S 15.0f
#define BALL_TRAJECTORY_HOLD_TIME_MS                  200U
/* 正负5cm任务专用控制器，单位分别为 度/cm、度/(cm/s)。 */
#define BALL_TRAJECTORY_POSITION_KP_DEG_PER_CM        0.30f
#define BALL_TRAJECTORY_VELOCITY_KP_DEG_PER_CM_S      0.35f
/* 加速度前馈初始关闭，先验证位置/速度反馈方向。 */
#define BALL_TRAJECTORY_ACCELERATION_FF_DEG_PER_M_S2  0.0f
/* 轨迹任务专用水管目标角度限制，避免控制器直接打到机械限位。 */
#define BALL_TRAJECTORY_PIPE_MIN_DEG                 -2.0f
#define BALL_TRAJECTORY_PIPE_MAX_DEG                  2.0f

/* 小球位置从正侧穿过零点到负侧时，是否将电机输出整体取反。 */
#define BALL_BALANCE_CROSSING_SIGN_ENABLE     0

/* 超声波避障阈值，单位 cm。当前 Ultrasonic 只负责测距，控制逻辑后面再接。 */
#define ULTRASONIC_STOP_DISTANCE_CM            15.0f

/* ZDT X42S 串口步进电机参数。实际接入前必须确认通信板、固件和电机菜单配置。 */
#define ZDT_STEPPER_ADDRESS                    0x01U
#define ZDT_STEPPER_MICROSTEP                  16U
#define ZDT_STEPPER_FULL_STEPS                 200U
#define ZDT_STEPPER_SPEED_RPM                  30U
#define ZDT_STEPPER_ACCELERATION               100U
/* 反拉阶段单独使用更高的速度和加速度，普通微调仍使用上面的参数。 */
#define ZDT_STEPPER_BRAKE_SPEED_RPM            300U
#define ZDT_STEPPER_BRAKE_ACCELERATION         150U
/* 预测停止后快速撤销反拉时使用的回正速度。 */
#define ZDT_STEPPER_RETURN_SPEED_RPM           350U
#define ZDT_STEPPER_RETURN_ACCELERATION        200U

/* 横梁角度到电机角度的机械换算。方向只在 ZDT 底层处理一次。 */
#define ZDT_BEAM_TRANSMISSION_RATIO            1.0f
#define ZDT_BEAM_DIRECTION_SIGN                -1.0f
#define ZDT_BEAM_ZERO_OFFSET_DEG               0.0f

#ifdef __cplusplus
namespace Tuning {

/* 来自蓝牙包 [slider,1,数值]：相对角度直行 PID 的 Kp。 */
inline float bluetoothSlider1 = STRAIGHT_ANGLE_PID_KP;

/* 来自蓝牙包 [slider,2,数值]：相对角度直行 PID 的 Ki。 */
inline float bluetoothSlider2 = STRAIGHT_ANGLE_PID_KI;

/* 来自蓝牙包 [slider,3,数值]：相对角度直行 PID 的 Kd。 */
inline float bluetoothSlider3 = STRAIGHT_ANGLE_PID_KD;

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

