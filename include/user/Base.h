#ifndef TISMARTCAR_BASE_H
#define TISMARTCAR_BASE_H

/*
 * 用户模块的基础接口约定。
 * 当前项目里的 LED、按键、电机、蓝牙等模块都沿用 init()/inject() 这两个名字，
 * 方便主初始化流程统一调用。Base 本身不保存状态，也不强制要求继承后重写。
 */
class Base {
public:
    // 模块初始化入口。不同模块会在自己的 init() 里清状态、拉默认电平或初始化软件变量。
    static void init();

    // 预留扩展入口。当前大多数模块为空实现，用来保持模块接口风格统一。
    static void inject();
};

#endif // TISMARTCAR_BASE_H
