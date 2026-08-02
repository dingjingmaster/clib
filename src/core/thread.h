#ifndef CLIB_THREAD_H
#define CLIB_THREAD_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef uintptr_t       CThreadId;
typedef struct _CThread CThread;
typedef void (*CThreadFunc) (void* userData);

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

/**
 * @brief 创建并启动线程。
 * @param func: 线程入口回调。
 * @param userData: 传给回调的数据。
 * @return 新线程对象；失败返回 NULL。
 * @note 线程入口返回后线程进入可 join 状态。
 */
C_API CThread* c_thread_new (CThreadFunc func, void* userData);

/**
 * @brief 等待线程结束。
 * @param thread: 有效线程对象。
 * @return 成功返回 true；重复 join 或平台等待失败返回 false。
 */
C_API bool c_thread_join (CThread* thread);

/**
 * @brief 释放线程对象。
 * @param thread: 已成功 join 的线程对象，可以为 NULL。
 * @return 成功释放返回 true；未 join 返回 false。
 */
C_API bool c_thread_free (CThread* thread);

C_END_EXTERN_C

#endif
