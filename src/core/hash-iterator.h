#ifndef CLIB_HASH_ITERATOR_H
#define CLIB_HASH_ITERATOR_H

#include <clib/hash-table.h>
#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CHashIterator CHashIterator;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建借用哈希表的堆分配迭代器。
 * @param table: 必须比迭代器存活更久的有效哈希表。
 * @return 新迭代器；失败返回 NULL 并设置 errno。
 */
C_API CHashIterator* c_hash_iterator_new (CHashTable* table);

/**
 * @brief 释放迭代器。
 * @param iterator: 迭代器，可以为 NULL。
 */
C_API void c_hash_iterator_free (CHashIterator* iterator);

/**
 * @brief 前进到下一个条目。
 * @param iterator: 有效迭代器。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @param hasEntry: 非空输出，接收是否取得条目。
 * @return 成功或到达结束返回 0；迭代失效返回 -1 并设置 errno。
 * @note 到达结束时不修改 key 和 value。
 */
C_API int c_hash_iterator_next (CHashIterator* iterator, void** key, void** value, bool* hasEntry);

/**
 * @brief 删除并析构当前条目。
 * @param iterator: 已成功取得当前条目的有效迭代器。
 * @return 成功返回 0；状态无效返回 -1 并设置 errno。
 */
C_API int c_hash_iterator_remove (CHashIterator* iterator);

/**
 * @brief 删除当前条目并转移所有权。
 * @param iterator: 已成功取得当前条目的有效迭代器。
 * @param key: 可选输出，接收拥有型键。
 * @param value: 可选输出，接收拥有型值。
 * @return 成功返回 0；状态无效返回 -1 并设置 errno。
 */
C_API int c_hash_iterator_steal (CHashIterator* iterator, void** key, void** value);

/**
 * @brief 替换当前条目的值。
 * @param iterator: 已成功取得当前条目的有效迭代器。
 * @param value: 成功时接管的新值。
 * @return 成功返回 0；状态无效返回 -1 并设置 errno。
 * @note 旧值与新值地址不同时执行值析构。
 */
C_API int c_hash_iterator_replace (CHashIterator* iterator, void* value);

C_END_EXTERN_C

#endif
