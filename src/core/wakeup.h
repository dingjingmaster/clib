#ifndef CLIB_WAKEUP_H
#define CLIB_WAKEUP_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CWakeup
{
    void* impl;
} CWakeup;

/** @brief 初始化 Wakeup；失败返回 -1 并设置 errno。 */
C_API int c_wakeup_init (CWakeup* wakeup);
/** @brief 关闭并清理 Wakeup。 */
C_API void c_wakeup_clear (CWakeup* wakeup);
/** @brief 发送唤醒信号；重复信号可合并。 */
C_API int c_wakeup_signal (CWakeup* wakeup);
/** @brief 消费当前唤醒状态；无待消费信号也返回成功。 */
C_API int c_wakeup_consume (CWakeup* wakeup);
/** @brief 获取可等待的读句柄；无效对象返回 -1。 */
C_API intptr_t c_wakeup_handle (const CWakeup* wakeup);

C_END_EXTERN_C

#endif
