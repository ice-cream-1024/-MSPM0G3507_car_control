#include "Pid.h"

tPid EncoderLPid;
tPid EncoderRPid;
tPid GxPid;
tPid TurnErrorPid;
tPid jiaoduPid;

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
    PID_Set(&EncoderLPid, 40.455, 0.0, 0.0);
    PID_Set(&EncoderRPid, 40.455, 0.0, 0.0);
    PID_Set(&TurnErrorPid, 5.2, 0.0, 10.0);
    PID_Set(&GxPid, 0.0, 0.0, 0.0);
    PID_Set(&jiaoduPid, 1.0, 0.0, 0.15);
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

void I_limit(tPid *pid, double low, double high)
{
    if (pid == 0) {
        return;
    }

    if (pid->err_sum < low) {
        pid->err_sum = low;
    }
    if (pid->err_sum > high) {
        pid->err_sum = high;
    }
}

double constrain_double(double amt, double low, double high)
{
    if (amt < low) {
        return low;
    }
    if (amt > high) {
        return high;
    }
    return amt;
}
