#ifndef CLIB_THREAD_POOL_H
#define CLIB_THREAD_POOL_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CThreadPool CThreadPool;
/* NOLINTEND(bugprone-reserved-identifier). */

typedef void (*CThreadPoolFunc) (void* task, void* userData);

C_API CThreadPool* c_thread_pool_new (size_t threadCount, CThreadPoolFunc func, void* userData);

/**
 * @brief 投递默认优先级任务。
 * @note 可与 close() 并发；调用按内部锁线性化。成功后任务由线程池执行，关闭后失败并由调用方保留任务所有权。
 */
C_API int c_thread_pool_push (CThreadPool* pool, void* task);

/**
 * @brief 按优先级投递任务。
 * @param pool: 有效线程池。
 * @param priority: 数值越小越先执行；同优先级保持 FIFO。
 * @param task: 任务指针，可以为 NULL。
 * @return 成功返回 0；参数无效或线程池已关闭返回 -1。
 * @note 只影响尚未被 worker 取出的任务，不打断执行中的任务。
 */
C_API int c_thread_pool_push_priority (CThreadPool* pool, int priority, void* task);

/** @brief 获取当前尚未被 worker 取出的任务数量快照。 */
C_API size_t c_thread_pool_pending (const CThreadPool* pool);

/**
 * @brief 取消当前仍在队列中的任务。
 * @param pool: 有效线程池。
 * @param cancelFunc: 取消回调，负责处理任务所有权。
 * @param userData: 传给取消回调的用户数据。
 * @param cancelled: 接收实际取消数量的位置。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 * @note 不影响正在执行的任务，不关闭线程池；调用方应同步后续 push。
 */
C_API int c_thread_pool_cancel_pending (CThreadPool* pool, CThreadPoolFunc cancelFunc, void* userData,
                                        size_t* cancelled);

C_API bool c_thread_pool_close (CThreadPool* pool);
C_API bool c_thread_pool_join (CThreadPool* pool);

/**
 * @brief 在限定总时间内等待线程池 worker 结束。
 * @param pool: 有效线程池。
 * @param timeoutMs: 最长等待毫秒数。
 * @return 全部 worker 已 join 返回 0；超时或等待失败返回 -1 并设置 errno。
 * @note 超时不终止 worker；解除阻塞后可再次调用本函数继续回收。
 */
C_API int c_thread_pool_join_timeout (CThreadPool* pool, uint32_t timeoutMs);

C_API bool c_thread_pool_free (CThreadPool* pool);

C_END_EXTERN_C

#endif
