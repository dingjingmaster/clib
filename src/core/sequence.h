#ifndef CLIB_SEQUENCE_H
#define CLIB_SEQUENCE_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CSequence CSequence;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建拥有型指针序列。
 * @param destroy: 删除元素时调用的可选析构回调。
 * @return 新序列；失败返回 NULL 并设置 errno。
 */
C_API CSequence* c_sequence_new (CDestroyNotify destroy);

/**
 * @brief 释放序列及其全部元素。
 * @param sequence: 序列，可以为 NULL。
 */
C_API void c_sequence_free (CSequence* sequence);

/**
 * @brief 获取序列元素数。
 * @param sequence: 有效序列。
 * @return 元素数；参数无效时返回 0 并设置 errno。
 */
C_API size_t c_sequence_size (const CSequence* sequence);

/**
 * @brief 判断序列是否为空。
 * @param sequence: 有效序列。
 * @return 空序列返回 true，否则返回 false；参数无效时返回 false 并设置 errno。
 */
C_API bool c_sequence_is_empty (const CSequence* sequence);

/**
 * @brief 清空序列并析构全部元素。
 * @param sequence: 有效序列。
 */
C_API void c_sequence_clear (CSequence* sequence);

/**
 * @brief 在序列末尾追加元素。
 * @param sequence: 有效序列。
 * @param value: 成功时由序列接管的元素。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 分配失败时不接管 value，并保持序列不变。
 */
C_API int c_sequence_append (CSequence* sequence, void* value);

/**
 * @brief 在序列开头插入元素。
 * @param sequence: 有效序列。
 * @param value: 成功时由序列接管的元素。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 分配失败时不接管 value，并保持序列不变。
 */
C_API int c_sequence_prepend (CSequence* sequence, void* value);

/**
 * @brief 在指定位置插入元素。
 * @param sequence: 有效序列。
 * @param index: 插入位置，可以等于当前元素数。
 * @param value: 成功时由序列接管的元素。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 分配失败时不接管 value，并保持序列不变。
 */
C_API int c_sequence_insert (CSequence* sequence, size_t index, void* value);

/**
 * @brief 获取指定位置的元素。
 * @param sequence: 有效序列。
 * @param index: 元素下标。
 * @param value: 可选输出，接收借用元素。
 * @return 找到元素返回 true；越界或参数无效时返回 false。
 * @note 失败时不修改 value；参数无效时设置 errno。
 */
C_API bool c_sequence_get (const CSequence* sequence, size_t index, void** value);

/**
 * @brief 替换指定位置的元素并析构旧元素。
 * @param sequence: 有效序列。
 * @param index: 元素下标。
 * @param value: 成功时由序列接管的新元素。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 新旧元素地址相同时不调用析构回调。
 */
C_API int c_sequence_replace (CSequence* sequence, size_t index, void* value);

/**
 * @brief 删除指定位置的元素并调用析构器。
 * @param sequence: 有效序列。
 * @param index: 元素下标。
 * @return 删除成功返回 true；越界或参数无效时返回 false。
 * @note 参数无效时设置 errno；析构回调在序列状态提交后执行。
 */
C_API bool c_sequence_remove (CSequence* sequence, size_t index);

/**
 * @brief 删除指定位置的元素并转移所有权。
 * @param sequence: 有效序列。
 * @param index: 元素下标。
 * @param value: 可选输出，接收拥有型元素。
 * @return 删除成功返回 true；越界或参数无效时返回 false。
 * @note 失败时不修改 value；参数无效时设置 errno。
 */
C_API bool c_sequence_steal (CSequence* sequence, size_t index, void** value);

/**
 * @brief 按位置顺序访问全部元素。
 * @param sequence: 有效序列。
 * @param visit: 非空访问回调。
 * @param userData: 传给回调的数据。
 * @return 参数有效返回 true，否则返回 false 并设置 errno。
 * @note 回调期间不得修改当前序列。
 */
C_API bool c_sequence_visit (const CSequence* sequence, CVisitFunc visit, void* userData);

C_END_EXTERN_C

#endif
