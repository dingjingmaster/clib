#ifndef CLIB_THREAD_H
#define CLIB_THREAD_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef uintptr_t       CThreadId;
typedef struct _CThread CThread;
typedef void (*CThreadFunc) (void* userData);
typedef struct
{
    uint32_t       key;
    CDestroyNotify destroy;
} CThreadPrivate;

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
C_API void c_thread_yield (void);

/**
 * @brief 创建并启动线程。
 * @param func: 线程入口回调。
 * @param userData: 传给回调的数据。
 * @return 新线程对象；失败返回 NULL。
 * @note 线程入口返回后线程进入可 join 状态。
 */
C_API CThread* c_thread_new (CThreadFunc func, void* userData);
C_API CThread* c_thread_new_named (const char* name, CThreadFunc func, void* userData);
C_API CThread* c_thread_ref (CThread* thread);
C_API void     c_thread_unref (CThread* thread);
C_API const char* c_thread_get_name (const CThread* thread);
C_API CThread* c_thread_get_current (void);
C_API bool c_thread_private_init (CThreadPrivate* privateKey, CDestroyNotify destroy);
C_API void* c_thread_private_get (CThreadPrivate* privateKey);
C_API bool c_thread_private_set (CThreadPrivate* privateKey, void* value);
C_API bool c_thread_private_replace (CThreadPrivate* privateKey, void* value);
C_API bool c_thread_private_clear (CThreadPrivate* privateKey);

/**
 * @brief 等待线程结束。
 * @param thread: 有效线程对象。
 * @return 成功返回 true；重复 join 或平台等待失败返回 false。
 */
C_API bool c_thread_join (CThread* thread);

/**
 * @brief 在限定时间内等待线程结束并回收线程句柄。
 * @param thread: 有效线程对象。
 * @param timeoutMs: 最长等待毫秒数；0 表示只检查当前完成状态。
 * @return 已完成并成功 join 返回 0；超时或平台等待失败返回 -1 并设置 errno。
 * @note 超时不会取消线程，也不会改变对象状态；调用方仍须随后 join/free。
 */
C_API int c_thread_join_timeout (CThread* thread, uint32_t timeoutMs);

/**
 * @brief 释放线程对象。
 * @param thread: 已成功 join 的线程对象，可以为 NULL。
 * @return 成功释放返回 true；未 join 返回 false。
 */
C_API bool c_thread_free (CThread* thread);

C_END_EXTERN_C

#endif
