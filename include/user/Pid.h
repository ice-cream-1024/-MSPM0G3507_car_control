#ifndef TISMARTCAR_PID_H
#define TISMARTCAR_PID_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 通用 PID 数据结构。
 * Kp/Ki/Kd 为 PID 参数；target_val/actual_val/err/output 用于保存最近一次计算过程。
 */
typedef struct {
    double Kp;          // 比例系数
    double Ki;          // 积分系数
    double Kd;          // 微分系数
    double target_val;  // 目标值
    double actual_val;  // 实际值
    double err;         // 当前误差：target_val - actual_val
    double err_last;    // 上一次误差，用于微分项
    double err_sum;     // 误差累计，用于积分项；当前不做积分限幅
    double output;      // PID 输出值
} tPid;

// 左轮编码器速度 PID：左轮目标速度 -> 左轮 PWM。
extern tPid EncoderLPid;

// 右轮编码器速度 PID：右轮目标速度 -> 右轮 PWM。
extern tPid EncoderRPid;

// 预留角速度 PID：以后需要陀螺仪角速度内环时使用。
extern tPid GxPid;

// 循迹 PID：八路循迹误差 -> 左右轮目标速度差 diff。
extern tPid TurnErrorPid;

// yaw 角度 PID：角度误差 -> 左右轮目标速度差。
extern tPid jiaoduPid;

// 固定角度直行 yaw PID：角度误差 -> 左右轮目标速度差。
extern tPid straightJiaoduPid;

// 按 TuningConfig.h 中的宏初始化所有 PID 参数，并清零 PID 状态。
void Pid_Init(void);

// 清零指定 PID 的目标、实际、误差、积分和输出，不修改 Kp/Ki/Kd。
void PID_Reset(tPid *pid);

// 设置指定 PID 的 Kp/Ki/Kd，并清零该 PID 的运行状态。
void PID_Set(tPid *pid, double kp, double ki, double kd);

// 计算一次 PID。actual_val 为实际值，target_val 为目标值，结果写入 pid->output。
void PID_caculate(tPid *pid, double actual_val, double target_val);

#ifdef __cplusplus
}
#endif

#endif // TISMARTCAR_PID_H
