#ifndef CLIB_TREE_ITERATOR_H
#define CLIB_TREE_ITERATOR_H

#include <clib/tree.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CTreeIterator CTreeIterator;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建借用树的有序迭代器。
 * @param tree: 有效树，必须比迭代器存活更久。
 * @return 新迭代器；失败返回 NULL 并设置 errno。
 */
C_API CTreeIterator* c_tree_iterator_new (CTree* tree);

/**
 * @brief 释放迭代器。
 * @param iterator: 迭代器，可以为 NULL。
 */
C_API void c_tree_iterator_free (CTreeIterator* iterator);

/**
 * @brief 定位到首个条目。
 * @param iterator: 有效迭代器。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @param hasEntry: 接收是否存在条目的非空输出。
 * @return 成功返回 0；迭代器失效或参数无效时返回 -1 并设置 errno。
 */
C_API int c_tree_iterator_first (CTreeIterator* iterator, void** key, void** value, bool* hasEntry);

/**
 * @brief 定位到末个条目。
 * @param iterator: 有效迭代器。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @param hasEntry: 接收是否存在条目的非空输出。
 * @return 成功返回 0；迭代器失效或参数无效时返回 -1 并设置 errno。
 */
C_API int c_tree_iterator_last (CTreeIterator* iterator, void** key, void** value, bool* hasEntry);

/**
 * @brief 向后移动到升序中的下一个条目。
 * @param iterator: 有效迭代器。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @param hasEntry: 接收是否取得条目的非空输出。
 * @return 成功返回 0；迭代器失效或参数无效时返回 -1 并设置 errno。
 * @note 初始迭代器从首项开始；越过末项后不会自动环回。
 */
C_API int c_tree_iterator_next (CTreeIterator* iterator, void** key, void** value, bool* hasEntry);

/**
 * @brief 向前移动到降序中的上一个条目。
 * @param iterator: 有效迭代器。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @param hasEntry: 接收是否取得条目的非空输出。
 * @return 成功返回 0；迭代器失效或参数无效时返回 -1 并设置 errno。
 * @note 初始迭代器从末项开始；越过首项后不会自动环回。
 */
C_API int c_tree_iterator_previous (CTreeIterator* iterator, void** key, void** value, bool* hasEntry);

/**
 * @brief 精确定位等价键。
 * @param iterator: 有效迭代器。
 * @param lookupKey: 查询键。
 * @param key: 可选输出，接收借用的树内原键。
 * @param value: 可选输出，接收借用值。
 * @param hasEntry: 接收是否找到的非空输出。
 * @return 成功返回 0；迭代器失效或参数无效时返回 -1 并设置 errno。
 */
C_API int c_tree_iterator_seek (CTreeIterator* iterator, const void* lookupKey, void** key, void** value,
                                bool* hasEntry);

/**
 * @brief 定位第一个不小于查询键的条目。
 * @param iterator: 有效迭代器。
 * @param lookupKey: 查询键。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @param hasEntry: 接收是否找到的非空输出。
 * @return 成功返回 0；迭代器失效或参数无效时返回 -1 并设置 errno。
 */
C_API int c_tree_iterator_lower_bound (CTreeIterator* iterator, const void* lookupKey, void** key, void** value,
                                       bool* hasEntry);

/**
 * @brief 定位第一个大于查询键的条目。
 * @param iterator: 有效迭代器。
 * @param lookupKey: 查询键。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @param hasEntry: 接收是否找到的非空输出。
 * @return 成功返回 0；迭代器失效或参数无效时返回 -1 并设置 errno。
 */
C_API int c_tree_iterator_upper_bound (CTreeIterator* iterator, const void* lookupKey, void** key, void** value,
                                       bool* hasEntry);

/**
 * @brief 取得当前借用键值。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @return 成功返回 0；没有当前项、迭代器失效或参数无效时返回 -1 并设置 errno。
 */
C_API int c_tree_iterator_get (CTreeIterator* iterator, void** key, void** value);

/**
 * @brief 删除当前项并析构键值。
 * @param iterator: 有效且具有当前项的迭代器。
 * @return 成功返回 0；没有当前项、迭代器失效或参数无效时返回 -1 并设置 errno。
 * @note 删除后可用 next 或 previous 分别从原后继或前驱继续。
 */
C_API int c_tree_iterator_remove (CTreeIterator* iterator);

/**
 * @brief 删除当前项并转移键值所有权。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param key: 可选输出，接收拥有型原键。
 * @param value: 可选输出，接收拥有型值。
 * @return 成功返回 0；没有当前项、迭代器失效或参数无效时返回 -1 并设置 errno。
 * @note 删除后可用 next 或 previous 分别从原后继或前驱继续。
 */
C_API int c_tree_iterator_steal (CTreeIterator* iterator, void** key, void** value);

/**
 * @brief 替换当前值并析构旧值。
 * @param iterator: 有效且具有当前项的迭代器。
 * @param value: 成功时接管的新值。
 * @return 成功返回 0；没有当前项、迭代器失效或参数无效时返回 -1 并设置 errno。
 * @note 新旧值地址相同时不调用析构回调。
 */
C_API int c_tree_iterator_replace (CTreeIterator* iterator, void* value);

C_END_EXTERN_C

#endif
