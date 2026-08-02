#ifndef CLIB_RW_LOCK_H
#define CLIB_RW_LOCK_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef struct _CRWLock
{
    void* impl;
} CRWLock;

/** 初始化读写锁。 */
C_API bool c_rw_lock_init (CRWLock* lock);
/** 清理读写锁；必须没有持有者时调用。 */
C_API void c_rw_lock_clear (CRWLock* lock);
/** 获取读锁。 */
C_API void c_rw_lock_reader_lock (CRWLock* lock);
/** 尝试获取读锁。 */
C_API bool c_rw_lock_reader_try_lock (CRWLock* lock);
/** 释放读锁。 */
C_API void c_rw_lock_reader_unlock (CRWLock* lock);
/** 获取写锁。 */
C_API void c_rw_lock_writer_lock (CRWLock* lock);
/** 尝试获取写锁。 */
C_API bool c_rw_lock_writer_try_lock (CRWLock* lock);
/** 释放写锁。 */
C_API void c_rw_lock_writer_unlock (CRWLock* lock);

C_END_EXTERN_C

#endif
