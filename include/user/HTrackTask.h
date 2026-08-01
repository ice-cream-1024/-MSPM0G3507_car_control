#ifndef H_TRACK_TASK_H
#define H_TRACK_TASK_H

#include <stdint.h>

/*
 * H题小车运行任务。
 * 每个控制接口只处理一个周期，不阻塞FreeRTOS任务。
 * 具体的编码器、循迹和电机底层操作由对应模块负责。
 */
namespace HTrackTask {

// 初始化H题运行状态，并清除上一次测量结果。
void init();

// 测量指定圈数的场地长度，并分别保存左右编码器的平均目标值。
// 由蓝牙KEY1人工开始一圈、KEY2人工结束一圈；不再依赖3456自动识别。
// 每圈距离均为“结束时累计值 - 开始时累计值”的绝对值，不要求上电时计数为零。
// trackPidId 为循迹PID编号，目前支持1和2。
void measureField(float baseSpeed, uint8_t lapCount, uint8_t trackPidId);

// 单车循迹：编码器距离作为主要停车条件，3456作为保护急停条件。
// 进入3456后保存起始编码器值，运行距离使用当前累计值减去该起始值。
// trackPidId 为循迹PID编号，目前支持1和2。
void singleCarTrack(float baseSpeed, uint8_t trackPidId);

// 当前单车循迹是否已经停车完成。供OLED菜单在T2任务完成时停止计时。
bool isSingleCarFinished();

// 当前带小球A到B任务是否已经停车完成。供OLED菜单在T4任务完成时停止计时。
bool isBallTrackFinished();

// 带小球循迹接口：使用编码器目标距离，启动和正常停车采用速度斜坡。
// KEY2仍然是立即急停；trackPidId 为循迹PID编号，目前支持1和2。
void trackWithBall(float baseSpeed, uint8_t trackPidId);

// 设置带球循迹的左右目标距离（任务5/6 用不同距离）。在 trackWithBall 前调用。
void setBallDistance(int64_t left, int64_t right);

} // namespace HTrackTask

#endif // H_TRACK_TASK_H
