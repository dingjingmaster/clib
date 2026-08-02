#ifndef CLIB_REC_MUTEX_H
#define CLIB_REC_MUTEX_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef struct _CRecMutex
{
    void* impl;
} CRecMutex;

/** 初始化可递归互斥锁。 */
C_API bool c_rec_mutex_init (CRecMutex* mutex);
/** 清理可递归互斥锁；必须在未加锁时调用。 */
C_API void c_rec_mutex_clear (CRecMutex* mutex);
/** 获取可递归互斥锁。 */
C_API void c_rec_mutex_lock (CRecMutex* mutex);
/** 尝试获取可递归互斥锁。 */
C_API bool c_rec_mutex_try_lock (CRecMutex* mutex);
/** 释放可递归互斥锁。 */
C_API void c_rec_mutex_unlock (CRecMutex* mutex);

C_END_EXTERN_C

#endif
