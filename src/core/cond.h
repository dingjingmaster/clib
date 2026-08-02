#ifndef CLIB_COND_H
#define CLIB_COND_H

#include <clib/macro.h>
#include <clib/mutex.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CCond
{
    void* impl;
} CCond;

/** 初始化条件变量。 */
C_API bool c_cond_init (CCond* condition);
/** 清理条件变量；不得仍有等待者。 */
C_API void c_cond_clear (CCond* condition);
/** 在 mutex 已锁定时等待条件变量。 */
C_API bool c_cond_wait (CCond* condition, CMutex* mutex);
/** 在 mutex 已锁定时限时等待条件变量；0 表示唤醒，1 表示超时，-1 表示失败。 */
C_API int c_cond_wait_timeout (CCond* condition, CMutex* mutex, uint32_t timeoutMs);
/** 唤醒一个或多个条件变量等待者。 */
C_API void c_cond_notify_all (CCond* condition);

C_END_EXTERN_C

#endif
