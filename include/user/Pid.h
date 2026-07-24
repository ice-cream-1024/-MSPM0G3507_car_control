#ifndef TISMARTCAR_PID_H
#define TISMARTCAR_PID_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double Kp;
    double Ki;
    double Kd;
    double target_val;
    double actual_val;
    double err;
    double err_last;
    double err_sum;
    double output;
} tPid;

extern tPid EncoderLPid;
extern tPid EncoderRPid;
extern tPid GxPid;
extern tPid TurnErrorPid;
extern tPid jiaoduPid;

void Pid_Init(void);
void PID_Reset(tPid *pid);
void PID_Set(tPid *pid, double kp, double ki, double kd);
void PID_caculate(tPid *pid, double actual_val, double target_val);
void I_limit(tPid *pid, double low, double high);
double constrain_double(double amt, double low, double high);

#ifdef __cplusplus
}
#endif

#endif // TISMARTCAR_PID_H