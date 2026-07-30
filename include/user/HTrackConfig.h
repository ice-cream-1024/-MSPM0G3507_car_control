#ifndef TISMARTCAR_H_TRACK_CONFIG_H
#define TISMARTCAR_H_TRACK_CONFIG_H

#include <cstdint>

/* H题问题2的一圈左右轮目标脉冲配置。当前只保存在RAM，不写Flash。 */
namespace HTrackConfig {

// 使用TuningConfig中的默认目标初始化当前参数。
void init();

// 获取当前左右轮一圈目标脉冲。
int64_t leftDistanceTarget();
int64_t rightDistanceTarget();

// 调整目标脉冲。每次由OLED菜单传入+10或-10。
bool adjustLeftDistance(int64_t delta);
bool adjustRightDistance(int64_t delta);

// 保留统一配置接口，当前RAM版本不需要周期处理。
void process();

// 当前版本不从Flash加载，始终返回false。
bool loadedFromFlash();

} // namespace HTrackConfig

#endif // TISMARTCAR_H_TRACK_CONFIG_H
