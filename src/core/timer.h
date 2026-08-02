#ifndef CLIB_TIMER_H
#define CLIB_TIMER_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CTimer
{
    int64_t startUs;
    int64_t elapsedUs;
    bool    active;
} CTimer;

/** 初始化并清零单调计时器。 */
C_API int c_timer_init (CTimer* timer);
/** 清零计时器。 */
C_API void c_timer_clear (CTimer* timer);
/** 启动或重新启动计时器。 */
C_API int c_timer_start (CTimer* timer);
/** 暂停计时器并保留已用时间。 */
C_API int c_timer_stop (CTimer* timer);
/** 从暂停位置继续计时。 */
C_API int c_timer_continue (CTimer* timer);
/** 重置计时器并开始计时。 */
C_API int c_timer_reset (CTimer* timer);
/** 查询累计已用微秒数。 */
C_API int c_timer_elapsed_us (const CTimer* timer, int64_t* elapsedUs);
/** 查询计时器是否处于运行状态。 */
C_API bool c_timer_is_active (const CTimer* timer);

C_END_EXTERN_C

#endif
