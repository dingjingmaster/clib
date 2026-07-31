#ifndef CLIB_QUEUE_H
#define CLIB_QUEUE_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CQueue CQueue;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建拥有型双端队列。
 * @param destroy: 可选元素析构器。
 * @return 新队列；失败时返回 NULL。
 */
C_API CQueue* c_queue_new (CDestroyNotify destroy);

/**
 * @brief 释放队列及剩余元素。
 * @param queue: 队列，可以为 NULL。
 */
C_API void c_queue_free (CQueue* queue);

/**
 * @brief 获取元素数。
 * @param queue: 有效队列。
 * @return 元素数。
 */
C_API size_t c_queue_size (const CQueue* queue);

/**
 * @brief 判断队列是否为空。
 * @param queue: 有效队列。
 * @return 空队列返回 true。
 */
C_API bool c_queue_is_empty (const CQueue* queue);

/**
 * @brief 清空队列并析构全部元素。
 * @param queue: 有效队列。
 */
C_API void c_queue_clear (CQueue* queue);

/**
 * @brief 复制队列。
 * @param queue: 来源队列。
 * @param copy: 可选复制回调。
 * @param userData: 回调数据。
 * @param destroy: 目标析构器。
 * @return 新队列；失败返回 NULL。
 */
C_API CQueue* c_queue_copy (const CQueue* queue, CCopyFunc copy, void* userData, CDestroyNotify destroy);

/**
 * @brief 同步遍历元素。
 * @param queue: 有效队列。
 * @param visit: 遍历回调。
 * @param userData: 回调数据。
 * @note 回调期间不得结构性修改 queue。
 */
C_API void c_queue_visit (CQueue* queue, CVisitFunc visit, void* userData);

/**
 * @brief 在队首插入并接管元素。
 * @param queue: 有效队列。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管。
 */
C_API int c_queue_push_front (CQueue* queue, void* value);

/**
 * @brief 在队尾插入并接管元素。
 * @param queue: 有效队列。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管。
 */
C_API int c_queue_push_back (CQueue* queue, void* value);

/**
 * @brief 在指定位置插入并接管元素。
 * @param queue: 有效队列。
 * @param index: 插入索引，可以等于当前 size。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管。
 */
C_API int c_queue_push_at (CQueue* queue, size_t index, void* value);

/**
 * @brief 获取队首元素。
 * @param queue: 有效队列。
 * @return 借用元素；空队列返回 NULL。
 */
C_API void* c_queue_peek_front (const CQueue* queue);

/**
 * @brief 获取队尾元素。
 * @param queue: 有效队列。
 * @return 借用元素；空队列返回 NULL。
 */
C_API void* c_queue_peek_back (const CQueue* queue);

/**
 * @brief 获取指定位置元素。
 * @param queue: 有效队列。
 * @param index: 元素索引。
 * @return 借用元素；越界返回 NULL。
 */
C_API void* c_queue_peek_at (const CQueue* queue, size_t index);

/**
 * @brief 弹出队首并转移所有权。
 * @param queue: 有效队列。
 * @return 队首元素；空队列返回 NULL。
 */
C_API void* c_queue_pop_front (CQueue* queue);

/**
 * @brief 弹出队尾并转移所有权。
 * @param queue: 有效队列。
 * @return 队尾元素；空队列返回 NULL。
 */
C_API void* c_queue_pop_back (CQueue* queue);

/**
 * @brief 弹出指定位置并转移所有权。
 * @param queue: 有效队列。
 * @param index: 元素索引。
 * @return 元素；越界返回 NULL。
 */
C_API void* c_queue_pop_at (CQueue* queue, size_t index);

/**
 * @brief 删除并析构队首元素。
 * @param queue: 有效队列。
 * @return 成功返回 0；空队列返回 -1。
 */
C_API int c_queue_drop_front (CQueue* queue);

/**
 * @brief 删除并析构队尾元素。
 * @param queue: 有效队列。
 * @return 成功返回 0；空队列返回 -1。
 */
C_API int c_queue_drop_back (CQueue* queue);

/**
 * @brief 删除并析构指定位置元素。
 * @param queue: 有效队列。
 * @param index: 元素索引。
 * @return 成功返回 0，越界返回 -1。
 */
C_API int c_queue_drop_at (CQueue* queue, size_t index);

/**
 * @brief 查找相同指针元素。
 * @param queue: 有效队列。
 * @param value: 匹配指针。
 * @param index: 可选结果索引。
 * @return 找到返回 true。
 */
C_API bool c_queue_find (const CQueue* queue, const void* value, size_t* index);

/**
 * @brief 使用相等回调查找元素。
 * @param queue: 有效队列。
 * @param value: 查找值。
 * @param equal: 相等回调。
 * @param index: 可选结果索引。
 * @return 找到返回 true。
 */
C_API bool c_queue_find_with (const CQueue* queue, const void* value, CEqualFunc equal, size_t* index);

/**
 * @brief 删除第一个相同指针元素。
 * @param queue: 有效队列。
 * @param value: 匹配指针。
 * @return 删除成功返回 true。
 */
C_API bool c_queue_remove (CQueue* queue, const void* value);

/**
 * @brief 删除全部相同指针元素。
 * @param queue: 有效队列。
 * @param value: 匹配指针。
 * @return 删除数量。
 */
C_API size_t c_queue_remove_all (CQueue* queue, const void* value);

/**
 * @brief 原地反转队列。
 * @param queue: 有效队列。
 */
C_API void c_queue_reverse (CQueue* queue);

C_END_EXTERN_C

#endif
