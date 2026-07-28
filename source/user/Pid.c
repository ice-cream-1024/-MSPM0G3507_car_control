#include "Pid.h"
#include "TuningConfig.h"

tPid EncoderLPid;
tPid EncoderRPid;
tPid GxPid;
tPid TurnErrorPid;
tPid jiaoduPid;
tPid straightJiaoduPid;

void PID_Reset(tPid *pid)
{
    if (pid == 0) {
        return;
    }

    pid->target_val = 0.0;
    pid->actual_val = 0.0;
    pid->err = 0.0;
    pid->err_last = 0.0;
    pid->err_sum = 0.0;
    pid->output = 0.0;
}

void PID_Set(tPid *pid, double kp, double ki, double kd)
{
    if (pid == 0) {
        return;
    }

    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
    PID_Reset(pid);
}

void Pid_Init(void)
{
    PID_Set(&EncoderLPid, ENCODER_LEFT_PID_KP, ENCODER_LEFT_PID_KI, ENCODER_LEFT_PID_KD);
    PID_Set(&EncoderRPid,
            ENCODER_RIGHT_FORWARD_PID_KP,
            ENCODER_RIGHT_FORWARD_PID_KI,
            ENCODER_RIGHT_FORWARD_PID_KD);
    PID_Set(&TurnErrorPid, TRACKER_PID_KP, TRACKER_PID_KI, TRACKER_PID_KD);
    PID_Set(&GxPid, GYRO_RATE_PID_KP, GYRO_RATE_PID_KI, GYRO_RATE_PID_KD);
    PID_Set(&jiaoduPid, ANGLE_PID_KP, ANGLE_PID_KI, ANGLE_PID_KD);
    PID_Set(&straightJiaoduPid,
            STRAIGHT_ANGLE_PID_KP,
            STRAIGHT_ANGLE_PID_KI,
            STRAIGHT_ANGLE_PID_KD);
}

void PID_caculate(tPid *pid, double actual_val, double target_val)
{
    if (pid == 0) {
        return;
    }

    pid->actual_val = actual_val;
    pid->target_val = target_val;
    pid->err = pid->target_val - pid->actual_val;
    pid->err_sum += pid->err;
    pid->output = pid->Kp * pid->err
                + pid->Ki * pid->err_sum
                + pid->Kd * (pid->err - pid->err_last);
    pid->err_last = pid->err;
}


