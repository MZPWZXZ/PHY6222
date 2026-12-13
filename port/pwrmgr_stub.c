/**
 * \file pwrmgr_stub.c
 * \brief 低功耗管理的最小实现(本工程不进入睡眠)
 *
 * 原厂 driver/pwrmgr/pwrmgr.c 依赖 ROM 中的睡眠流程,且其
 * `_section_standby_code_` 同时存放代码与数据,不符合 GCC 的段类型规则。
 * 本工程为常供电调试/应用框架,睡眠策略固定为"不睡眠",
 * 因此在这里提供满足驱动链接需求的最小实现:
 *   - 原厂 pwrmgr.c 仍完整保留在 third_party 中,需要低功耗时可直接启用,
 *     并按 docs/porting.md 处理段冲突。
 */
#include "bus_dev.h"
#include "pwrmgr.h"

/**
 * \brief 初始化电源管理(空实现)
 * \param None
 * \return 0
 */
int hal_pwrmgr_init(void)
{
    return 0;
}

/**
 * \brief 申请阻止睡眠(空实现)
 * \param mod 模块号
 * \return 0
 */
int hal_pwrmgr_lock(MODULE_e mod)
{
    (void)mod;
    return 0;
}

/**
 * \brief 释放睡眠阻止(空实现)
 * \param mod 模块号
 * \return 0
 */
int hal_pwrmgr_unlock(MODULE_e mod)
{
    (void)mod;
    return 0;
}

/**
 * \brief 注册模块的睡眠/唤醒回调(空实现)
 * \param mod 模块号
 * \param sleepHandle 睡眠回调
 * \param wakeupHandle 唤醒回调
 * \return 0
 */
int hal_pwrmgr_register(MODULE_e mod, pwrmgr_Hdl_t sleepHandle, pwrmgr_Hdl_t wakeupHandle)
{
    (void)mod;
    (void)sleepHandle;
    (void)wakeupHandle;
    return 0;
}

/**
 * \brief 注销模块回调(空实现)
 * \param mod 模块号
 * \return 0
 */
int hal_pwrmgr_unregister(MODULE_e mod)
{
    (void)mod;
    return 0;
}
