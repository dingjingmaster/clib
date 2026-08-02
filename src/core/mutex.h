#ifndef CLIB_MUTEX_H
#define CLIB_MUTEX_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef struct _CMutex
{
    void* impl;
} CMutex;

/** 初始化互斥锁。 */
C_API bool c_mutex_init (CMutex* mutex);
/** 清理互斥锁；必须在未加锁时调用。 */
C_API void c_mutex_clear (CMutex* mutex);
/** 获取互斥锁。 */
C_API void c_mutex_lock (CMutex* mutex);
/** 尝试获取互斥锁。 */
C_API bool c_mutex_try_lock (CMutex* mutex);
/** 释放互斥锁。 */
C_API void c_mutex_unlock (CMutex* mutex);

C_END_EXTERN_C

#endif
