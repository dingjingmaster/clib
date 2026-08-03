#ifndef CLIB_THREAD_POOL_H
#define CLIB_THREAD_POOL_H

#include <clib/error.h>
#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CThreadPool CThreadPool;
/* NOLINTEND(bugprone-reserved-identifier). */

typedef void (*CThreadPoolFunc) (void* task, void* userData);
typedef int (*CThreadPoolResultFunc) (void* task, void* userData, CError** error);

C_API CThreadPool* c_thread_pool_new (size_t threadCount, CThreadPoolFunc func, void* userData);

/**
 * @brief 创建使用任务结果回调的线程池。
 * @param func: 返回 0 表示成功、-1 表示失败的任务回调；失败时可写入 error。
 * @note 这是 opt-in 失败传播 API，不改变 c_thread_pool_new() 的既有回调语义。
 */
C_API CThreadPool* c_thread_pool_new_with_result (size_t threadCount, CThreadPoolResultFunc func, void* userData);

/**
 * @brief 创建收集全部任务失败的线程池。
 * @param func: 返回 0 表示成功、-1 表示失败的任务回调；失败时可写入 error。
 * @note 仅此 opt-in 构造收集全部错误；使用 c_thread_pool_get_failures() 查询。
 */
C_API CThreadPool* c_thread_pool_new_with_result_collect (size_t threadCount, CThreadPoolResultFunc func,
                                                          void* userData);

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

/**
 * @brief 获取已完成线程池中的首个任务失败。
 * @param pool: 已成功 join 的结果线程池。
 * @param error: 接收独立错误副本的位置，调用前必须为 NULL。
 * @return 没有任务失败返回 0；存在任务失败返回 1；参数无效、尚未 join 或复制失败返回 -1。
 * @note 任务失败按 worker 实际观察时序记录，不按入队顺序保证；返回错误由调用方使用 c_error_free() 释放。
 */
C_API int c_thread_pool_get_failure (const CThreadPool* pool, CError** error);

/**
 * @brief 获取线程池运行中的首个任务失败快照。
 * @param pool: result pool；可以尚未 close 或 join。
 * @param error: 接收独立错误副本的位置，调用前必须为 NULL。
 * @return 尚未观察到失败返回 0；存在失败返回 1；参数无效或复制失败返回 -1。
 * @note 快照只反映查询线性化前已由 worker 记录的失败，不清除状态；返回错误由调用方使用 c_error_free() 释放。
 */
C_API int c_thread_pool_get_failure_snapshot (const CThreadPool* pool, CError** error);

/**
 * @brief 获取收集型线程池已完成任务的全部失败。
 * @param pool: 已成功 join 的收集型 result pool。
 * @param errors: 接收拥有型 CError 指针数组的位置；无失败时写入 NULL。
 * @param count: 接收数组元素数的位置。
 * @return 成功返回 0；非收集池返回 -1/ENOTSUP，未 join 返回 -1/EBUSY，收集不完整或复制失败返回 -1/ENOMEM。
 * @note 成功后数组由调用方拥有；逐项使用 c_error_free()，再使用 c_free() 释放数组。失败时输出保持不变。
 */
C_API int c_thread_pool_get_failures (const CThreadPool* pool, CError*** errors, size_t* count);

C_API bool c_thread_pool_free (CThreadPool* pool);

C_END_EXTERN_C

#endif
