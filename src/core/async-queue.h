#ifndef CLIB_ASYNC_QUEUE_H
#define CLIB_ASYNC_QUEUE_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CAsyncQueue CAsyncQueue;
/* NOLINTEND(bugprone-reserved-identifier). */

/**
 * @brief 创建线程安全的非阻塞拥有型队列。
 * @param destroy: 可选元素析构器。
 * @return 新队列；失败返回 NULL。
 */
C_API CAsyncQueue* c_async_queue_new (CDestroyNotify destroy);
C_API CAsyncQueue* c_async_queue_ref (CAsyncQueue* queue);
C_API void         c_async_queue_unref (CAsyncQueue* queue);

/**
 * @brief 释放队列及剩余元素。
 * @param queue: 队列，可以为 NULL。
 * @note 释放期间不得有其他线程访问 queue。
 */
C_API void c_async_queue_free (CAsyncQueue* queue);
C_API int  c_async_queue_lock (CAsyncQueue* queue);
C_API int  c_async_queue_unlock (CAsyncQueue* queue);

/**
 * @brief 将元素加入队尾并转移所有权。
 * @param queue: 有效队列。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管。
 */
C_API int c_async_queue_push (CAsyncQueue* queue, void* value);
C_API int c_async_queue_push_front (CAsyncQueue* queue, void* value);
C_API int c_async_queue_push_unlocked (CAsyncQueue* queue, void* value);
C_API int c_async_queue_push_sorted (CAsyncQueue* queue, void* value, CCompareDataFunc compare, void* userData);
C_API int c_async_queue_push_sorted_unlocked (CAsyncQueue* queue, void* value, CCompareDataFunc compare, void* userData);

/**
 * @brief 尝试弹出队首元素并转移所有权。
 * @param queue: 有效队列。
 * @param value: 输出元素指针；成功时可为 NULL。
 * @return 成功返回 true；队列为空返回 false。
 */
C_API bool c_async_queue_try_pop (CAsyncQueue* queue, void** value);
C_API bool c_async_queue_try_pop_unlocked (CAsyncQueue* queue, void** value);
C_API bool c_async_queue_remove (CAsyncQueue* queue, const void* value);

/**
 * @brief 等待并弹出队首元素。
 * @param queue: 有效队列。
 * @param value: 输出元素指针；成功时可为 NULL。
 * @return 成功返回 true。
 * @note 当前实现使用原子自旋等待；调用方应避免在无生产者时永久等待。
 */
C_API bool c_async_queue_pop (CAsyncQueue* queue, void** value);

/**
 * @brief 在限定时间内等待并弹出队首元素。
 * @param queue: 有效队列。
 * @param value: 输出元素指针；超时或关闭空队列时保持不变。
 * @param timeoutMs: 最长等待毫秒数；0 表示只检查当前队列。
 * @return 成功返回 true；超时返回 false 并设置 ETIMEDOUT，关闭空队列返回 false。
 */
C_API bool c_async_queue_pop_timeout (CAsyncQueue* queue, void** value, uint32_t timeoutMs);

/**
 * @brief 关闭队列，不再接受新元素。
 * @param queue: 有效队列。
 * @return 首次关闭返回 true；已经关闭返回 false。
 * @note 已入队元素仍可被取出。
 */
C_API bool c_async_queue_close (CAsyncQueue* queue);

/**
 * @brief 判断队列是否已关闭。
 * @param queue: 有效队列。
 * @return 已关闭返回 true。
 */
C_API bool c_async_queue_is_closed (const CAsyncQueue* queue);

/**
 * @brief 获取当前元素数。
 * @param queue: 有效队列。
 * @return 元素数。
 */
C_API size_t c_async_queue_length (const CAsyncQueue* queue);
C_API size_t c_async_queue_length_unlocked (const CAsyncQueue* queue);

C_END_EXTERN_C

#endif
