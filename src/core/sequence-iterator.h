#ifndef CLIB_SEQUENCE_ITERATOR_H
#define CLIB_SEQUENCE_ITERATOR_H

#include <clib/sequence.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CSequenceIterator CSequenceIterator;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建借用序列的迭代器。
 * @param sequence: 有效序列，必须比迭代器存活更久。
 * @return 新迭代器；失败返回 NULL 并设置 errno。
 */
C_API CSequenceIterator* c_sequence_iterator_new (CSequence* sequence);
/**
 * @brief 释放迭代器。
 * @param iterator: 迭代器，可以为 NULL。
 */
C_API void c_sequence_iterator_free (CSequenceIterator* iterator);
/**
 * @brief 定位首项。
 * @param iterator: 有效迭代器。
 * @param value: 可选借用输出。
 * @param hasEntry: 非空状态输出。
 * @return 成功返回 0；失效或参数无效返回 -1。
 */
C_API int c_sequence_iterator_first (CSequenceIterator* iterator, void** value, bool* hasEntry);
/**
 * @brief 定位末项。
 * @param iterator: 有效迭代器。
 * @param value: 可选借用输出。
 * @param hasEntry: 非空状态输出。
 * @return 成功返回 0；失效或参数无效返回 -1。
 */
C_API int c_sequence_iterator_last (CSequenceIterator* iterator, void** value, bool* hasEntry);
/**
 * @brief 按下标定位。
 * @param iterator: 有效迭代器。
 * @param index: 下标。
 * @param value: 可选借用输出。
 * @param hasEntry: 非空状态输出。
 * @return 成功返回 0；失效或参数无效返回 -1。
 */
C_API int c_sequence_iterator_at (CSequenceIterator* iterator, size_t index, void** value, bool* hasEntry);
/**
 * @brief 移动到下一项。
 * @param iterator: 有效迭代器。
 * @param value: 可选借用输出。
 * @param hasEntry: 非空状态输出。
 * @return 成功返回 0；失效或参数无效返回 -1。
 */
C_API int c_sequence_iterator_next (CSequenceIterator* iterator, void** value, bool* hasEntry);
/**
 * @brief 移动到上一项。
 * @param iterator: 有效迭代器。
 * @param value: 可选借用输出。
 * @param hasEntry: 非空状态输出。
 * @return 成功返回 0；失效或参数无效返回 -1。
 */
C_API int c_sequence_iterator_previous (CSequenceIterator* iterator, void** value, bool* hasEntry);
/**
 * @brief 获取当前项。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param value: 可选借用输出。
 * @return 成功返回 0；失效、无当前项或参数无效返回 -1。
 */
C_API int c_sequence_iterator_get (CSequenceIterator* iterator, void** value);
/**
 * @brief 获取当前项的位置。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param position: 非空位置输出。
 * @return 成功返回 0；失效、无当前项或参数无效返回 -1。
 */
C_API int c_sequence_iterator_position (CSequenceIterator* iterator, size_t* position);
/**
 * @brief 在当前项前插入。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param value: 成功时接管的元素。
 * @return 成功返回 0；失败返回 -1。
 */
C_API int c_sequence_iterator_insert_before (CSequenceIterator* iterator, void* value);
/**
 * @brief 在当前项后插入。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param value: 成功时接管的元素。
 * @return 成功返回 0；失败返回 -1。
 */
C_API int c_sequence_iterator_insert_after (CSequenceIterator* iterator, void* value);
/**
 * @brief 替换当前项并析构旧元素。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param value: 成功时接管的元素。
 * @return 成功返回 0；失败返回 -1。
 */
C_API int c_sequence_iterator_replace (CSequenceIterator* iterator, void* value);
/**
 * @brief 删除并析构当前项。
 * @param iterator: 有效且具有当前项的迭代器。
 * @return 成功返回 0；失败返回 -1。
 */
C_API int c_sequence_iterator_remove (CSequenceIterator* iterator);
/**
 * @brief 删除并转移当前项所有权。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param value: 可选拥有型输出。
 * @return 成功返回 0；失败返回 -1。
 */
C_API int        c_sequence_iterator_steal (CSequenceIterator* iterator, void** value);
C_API int        c_sequence_iterator_is_begin (const CSequenceIterator* iterator, bool* result);
C_API int        c_sequence_iterator_is_end (const CSequenceIterator* iterator, bool* result);
C_API CSequence* c_sequence_iterator_sequence (const CSequenceIterator* iterator);

C_END_EXTERN_C
#endif
