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
#define H_TRACK_PID_1_KP                       175.0
#define H_TRACK_PID_1_KI                       0.0
#define H_TRACK_PID_1_KD                       2.0

/* H题2号循迹 PID：带小球循迹。 */
#define H_TRACK_PID_2_KP                       30.0
#define H_TRACK_PID_2_KI                       0.0
#define H_TRACK_PID_2_KD                       1.5

/* H题3号循迹 PID：任务5/6 带球循迹，占位同 PID2，按实测改。 */
#define H_TRACK_PID_3_KP                       120.0
#define H_TRACK_PID_3_KI                       0.0
#define H_TRACK_PID_3_KD                       0.5

/* 问题2：单车循迹一圈目标，保留原来的左右轮目标脉冲。 */
#define H_TRACK_LEFT_DISTANCE_TARGET           9700LL
#define H_TRACK_RIGHT_DISTANCE_TARGET          6686LL

/* T2 接近终点后的减速和自动找线参数。 */
#define H_TRACK_SINGLE_CONTROL_PERIOD_MS       10U

#define H_TRACK_SINGLE_STOP_RAMP_TIME_MS      6000U
#define H_TRACK_SINGLE_MARKER_MIN_PROGRESS     1.26
#define H_TRACK_SINGLE_MARKER_SETTLE_TIME_MS   300U
#define H_TRACK_SINGLE_SEARCH_SPEED            80.0f
#define H_TRACK_SINGLE_SEARCH_RANGE            400LL
/* 回到识别黑线时的编码器位置，左右轮各自允许的误差。 */
#define H_TRACK_SINGLE_RETURN_TOLERANCE        5LL

/* 问题4：A到B带小球行驶的独立目标脉冲。 */
#define H_TRACK_BALL_LEFT_DISTANCE_TARGET     2215LL
#define H_TRACK_BALL_RIGHT_DISTANCE_TARGET    2215LL

/* 任务5（一圈中心保持）带球循迹距离，占位值，按实测量改。 */
#define H_TRACK_BALL_LEFT_DISTANCE_TARGET_5   12700LL
#define H_TRACK_BALL_RIGHT_DISTANCE_TARGET_5  9686LL
/* 任务6（一圈任意位置保持）带球循迹距离，占位值，按实测量改。 */
#define H_TRACK_BALL_LEFT_DISTANCE_TARGET_6   12700LL
#define H_TRACK_BALL_RIGHT_DISTANCE_TARGET_6  9686LL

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
/* 刹车提前系数：大于1时提前进入减速，但停车目标位置不变。 */
#define H_TRACK_BALL_BRAKING_DISTANCE_SCALE  1.70f

/* T4 使用的八路循迹权重，保持原来的参数。 */
#define TRACKER_WEIGHT_1                       7.0f
#define TRACKER_WEIGHT_2                       5.0f
#define TRACKER_WEIGHT_3                       3.0f
#define TRACKER_WEIGHT_4                       1.0f
#define TRACKER_WEIGHT_5                      -1.0f
#define TRACKER_WEIGHT_6                      -3.0f
#define TRACKER_WEIGHT_7                      -5.0f
#define TRACKER_WEIGHT_8                      -7.0f

/* T2 使用的循迹权重，来自刚刚调试的 T2 版本。 */
#define H_TRACK_T2_WEIGHT_1                   30.0f
#define H_TRACK_T2_WEIGHT_2                   20.0f
#define H_TRACK_T2_WEIGHT_3                   10.0f
#define H_TRACK_T2_WEIGHT_4                    1.0f
#define H_TRACK_T2_WEIGHT_5                   -1.0f
#define H_TRACK_T2_WEIGHT_6                  -10.0f
#define H_TRACK_T2_WEIGHT_7                  -20.0f
#define H_TRACK_T2_WEIGHT_8                  -30.0f

/* T3（任务5/6）使用的循迹权重，占位同 T4，按实测改。 */
#define H_TRACK_T3_WEIGHT_1                    18.0f
#define H_TRACK_T3_WEIGHT_2                    12.0f
#define H_TRACK_T3_WEIGHT_3                    6.0f
#define H_TRACK_T3_WEIGHT_4                    1.0f
#define H_TRACK_T3_WEIGHT_5                   -1.0f
#define H_TRACK_T3_WEIGHT_6                   -6.0f
#define H_TRACK_T3_WEIGHT_7                   -12.0f
#define H_TRACK_T3_WEIGHT_8                   -18.0f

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
#define BALL_BALANCE_TARGET_X_MM                         -1.2f
#define BALL_BALANCE_POSITION_PID_KP_DEG_PER_CM          0.3f
#define BALL_BALANCE_POSITION_PID_KI_DEG_PER_CM          0.1f
#define BALL_BALANCE_POSITION_PID_KD_DEG_PER_CM          0.0f
/*
 * 目标位置静态补偿：不同目标位置由于水管挠度、支撑摩擦和机构误差，
 * 即使小球速度为0，也可能需要不同的水管角度才能保持不动。
 * 静态补偿 = 固定偏置 + 目标位置(cm) * 位置斜率。
 * 初次测试保持为0，确认方向后再根据实测稳态误差调整斜率。
 */
#define BALL_BALANCE_STATIC_TARGET_BIAS_DEG              0.0f
#define BALL_BALANCE_STATIC_TARGET_SLOPE_DEG_PER_CM     0.0f

/* 条件积分只在目标附近且小球速度较低时生效。 */
#define BALL_BALANCE_INTEGRAL_ENABLE_ERROR_MM            80.0f
#define BALL_BALANCE_INTEGRAL_ENABLE_SPEED_MM_PER_S      20.0f
#define BALL_BALANCE_INTEGRAL_ENABLE_CHASSIS_SPEED_PPS   50.0f
#define BALL_BALANCE_INTEGRAL_OUTPUT_LIMIT_DEG            2.0f
#define BALL_BALANCE_CONTROL_PERIOD_S                    0.020f

/* 平衡钢珠速度 PID：小球速度 -> 水管目标角度，单位：度。 */
#define BALL_BALANCE_VELOCITY_PID_KP_DEG_PER_CM_S        1.0f
#define BALL_BALANCE_VELOCITY_PID_KI_DEG_PER_CM_S        0.0f
#define BALL_BALANCE_VELOCITY_PID_KD_DEG_PER_CM_S        0.0f

/* 接近目标时的提前刹车参数。 */
#define BALL_BALANCE_BRAKE_DECEL_MM_PER_S2               150.0f
#define BALL_BALANCE_BRAKE_MARGIN_MM                    20.0f
#define BALL_BALANCE_BRAKE_VELOCITY_GAIN_SCALE           9.0f
#define BALL_BALANCE_BRAKE_TRANSITION_MM                25.0f
#define BALL_BALANCE_RETURN_WINDOW_MM                    8.0f

/* 小球从正侧穿过零点到负侧时是否翻转输出。 */
#define BALL_BALANCE_CROSSING_SIGN_ENABLE                0

/* 底盘起步/停车惯性前馈。正值表示底盘加速时增加正向水管角度。 */
/* 编码器底盘速度采样周期，必须与钢球控制任务周期一致。 */
#define BALL_BALANCE_CHASSIS_SPEED_SAMPLE_MS             20U
/* 底盘加速度一阶滤波系数，范围0~1；越大响应越快但噪声越大。 */
#define BALL_BALANCE_CHASSIS_ACCELERATION_FILTER_ALPHA   0.25f
/* 起步目标加速度前馈滤波系数，范围0~1；越大响应越快。 */
#define BALL_BALANCE_START_ACCELERATION_FILTER_ALPHA     0.80f
/* 减速目标加速度前馈滤波系数，范围0~1；越大响应越快。 */
#define BALL_BALANCE_BRAKE_ACCELERATION_FILTER_ALPHA     0.90f
/* 底盘加速度 -> 水管角度前馈增益，单位：度/(pps/s)。 */
#define BALL_BALANCE_CHASSIS_ACCELERATION_KA_DEG_PER_PPS_S 0.0035f
/* 底盘减速阶段专用前馈增益；刹车惯性较大时单独提高。 */
#define BALL_BALANCE_CHASSIS_BRAKING_KA_DEG_PER_PPS_S      0.0060f
/* 起步前馈随底盘实际速度增加而衰减的速度范围，单位：pps。 */
#define BALL_BALANCE_CHASSIS_ACCELERATION_GAIN_FULL_SPEED_PPS 550.0f
/* 起步前馈在衰减区间末端保留的最小比例。 */
#define BALL_BALANCE_CHASSIS_ACCELERATION_GAIN_MIN_SCALE      0.25f
/* 前馈方向；若起步时补偿方向相反，改为-1.0f。 */
#define BALL_BALANCE_CHASSIS_ACCELERATION_OUTPUT_SIGN    1.0f

/* 超声波避障阈值，单位 cm。当前 Ultrasonic 只负责测距，控制逻辑后面再接。 */
#define ULTRASONIC_STOP_DISTANCE_CM            15.0f

/* ZDT X42S 串口步进电机参数。实际接入前必须确认通信板、固件和电机菜单配置。 */
#define ZDT_STEPPER_ADDRESS                    0x01U
#define ZDT_STEPPER_MICROSTEP                  16U
#define ZDT_STEPPER_FULL_STEPS                 200U
#define ZDT_STEPPER_SPEED_RPM                  30U
#define ZDT_STEPPER_ACCELERATION               100U
/* 反拉阶段单独使用更高的速度和加速度。 */
#define ZDT_STEPPER_BRAKE_SPEED_RPM            300U
#define ZDT_STEPPER_BRAKE_ACCELERATION         150U
/* 快速回正阶段使用的速度和加速度。 */
#define ZDT_STEPPER_RETURN_SPEED_RPM           350U
#define ZDT_STEPPER_RETURN_ACCELERATION        200U

/* 横梁角度到电机角度的机械换算，只在一个地方处理方向和传动比。 */
#define ZDT_BEAM_TRANSMISSION_RATIO            1.0f
#define ZDT_BEAM_DIRECTION_SIGN                -1.0f
#define ZDT_BEAM_ZERO_OFFSET_DEG               0.0f

#ifdef __cplusplus
namespace Tuning {

/* 菜单 7 实时调节的 4 个变量，初值取自宏定义。运行 T1/T2/T5/T6 时读这里。 */
inline int64_t hTrackLeftDistanceTarget  = H_TRACK_LEFT_DISTANCE_TARGET;
inline int64_t hTrackRightDistanceTarget = H_TRACK_RIGHT_DISTANCE_TARGET;
inline float   hTrackPid1Kp              = H_TRACK_PID_1_KP;
inline float   hTrackPid3Kp              = H_TRACK_PID_3_KP;

/* 来自蓝牙包 [slider,1,数值]：PID3 的 KP（任务5/6）。 */
inline float bluetoothSlider1 = H_TRACK_PID_3_KP;

/* 来自蓝牙包 [slider,2,数值]：PID3 的 KI（任务5/6）。 */
inline float bluetoothSlider2 = H_TRACK_PID_3_KI;

/* 来自蓝牙包 [slider,3,数值]：PID3 的 KD（任务5/6）。 */
inline float bluetoothSlider3 = H_TRACK_PID_3_KD;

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

/* T2停车调试事件：由HTrackTask写入，由低优先级蓝牙调试任务发送后清除。 */
inline volatile bool hTrackMarkerEvent = false;
inline volatile uint8_t hTrackMarkerRaw = 0U;
/* 0=前进识别，1=停车后搜索识别，2=回到记录位置时识别。 */
inline volatile uint8_t hTrackMarkerPhase = 0U;
/* 0=黑线触发，1=编码器触发，2=接近目标但未识别到黑线。 */
inline volatile uint8_t hTrackMarkerReason = 0U;
/* T2因左右编码器均达到目标而进入对齐流程时发送一次。 */
inline volatile bool hTrackEncoderStopEvent = false;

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

