#ifndef CLIB_THREAD_H
#define CLIB_THREAD_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef uintptr_t CThreadId;

#define C_THREAD_ID_INVALID ((CThreadId)0)

/**
 * @brief 获取当前线程身份。
 * @return 当前线程 ID；不会返回 C_THREAD_ID_INVALID。
 * @note ID 仅保证在当前进程和线程生命周期内可用于比较，不用于持久化。
 */
C_API CThreadId c_thread_self (void);

/**
 * @brief 比较两个线程身份。
 * @param left: 左侧线程 ID。
 * @param right: 右侧线程 ID。
 * @return 相同返回 true。
 */
C_API bool c_thread_equal (CThreadId left, CThreadId right);

C_END_EXTERN_C

#endif
