#ifndef CLIB_HASH_TABLE_H
#define CLIB_HASH_TABLE_H

#include <clib/list.h>
#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CHashTable CHashTable;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 访问哈希表键值的回调函数。
 * @param key: 当前借用键。
 * @param value: 当前借用值。
 * @param userData: 调用方数据。
 */
typedef void (*CHashVisitFunc) (void* key, void* value, void* userData);

/**
 * @brief 判断哈希表条目是否匹配的回调函数。
 * @param key: 当前借用键。
 * @param value: 当前借用值。
 * @param userData: 调用方数据。
 * @return 匹配返回 true，否则返回 false。
 */
typedef bool (*CHashPredicateFunc) (const void* key, const void* value, void* userData);

/**
 * @brief 创建拥有型哈希表。
 * @param hash: 非空键哈希回调。
 * @param equal: 非空键相等回调。
 * @param keyDestroy: 可选键析构回调。
 * @param valueDestroy: 可选值析构回调。
 * @return 新哈希表；失败返回 NULL 并设置 errno。
 */
C_API CHashTable* c_hash_table_new (CHashFunc hash, CEqualFunc equal, CDestroyNotify keyDestroy,
                                    CDestroyNotify valueDestroy);
C_API CHashTable* c_hash_table_ref (CHashTable* table);
C_API void        c_hash_table_unref (CHashTable* table);

/**
 * @brief 释放哈希表及其全部键值。
 * @param table: 哈希表，可以为 NULL。
 */
C_API void c_hash_table_free (CHashTable* table);

/**
 * @brief 获取哈希表中的条目数。
 * @param table: 有效哈希表。
 * @return 条目数。
 */
C_API size_t c_hash_table_size (const CHashTable* table);

/**
 * @brief 判断哈希表是否为空。
 * @param table: 有效哈希表。
 * @return 空表返回 true，否则返回 false。
 */
C_API bool c_hash_table_is_empty (const CHashTable* table);

/**
 * @brief 清空哈希表并析构全部键值。
 * @param table: 有效哈希表。
 */
C_API void c_hash_table_clear (CHashTable* table);

/**
 * @brief 插入键值；等价键存在时保留原键并替换值。
 * @param table: 有效哈希表。
 * @param key: 成功时接管的键；等价键存在时析构该传入键。
 * @param value: 成功时接管的值。
 * @param inserted: 可选输出，接收是否新增条目。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 分配失败时不接管 key 或 value，并保持哈希表不变。
 */
C_API int c_hash_table_insert (CHashTable* table, void* key, void* value, bool* inserted);

/**
 * @brief 插入键值；等价键存在时替换原键和值。
 * @param table: 有效哈希表。
 * @param key: 成功时接管的键。
 * @param value: 成功时接管的值。
 * @param inserted: 可选输出，接收是否新增条目。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 分配失败时不接管 key 或 value，并保持哈希表不变。
 */
C_API int c_hash_table_replace (CHashTable* table, void* key, void* value, bool* inserted);

/**
 * @brief 以集合模式插入键。
 * @param table: valueDestroy 必须为 NULL 的有效哈希表。
 * @param key: 成功时接管的键。
 * @param inserted: 可选输出，接收是否新增条目。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 集合条目的值为 NULL；失败不接管 key。
 */
C_API int c_hash_table_add (CHashTable* table, void* key, bool* inserted);

/**
 * @brief 查找键并取得表内原键和值。
 * @param table: 有效哈希表。
 * @param lookupKey: 查询键。
 * @param storedKey: 可选输出，接收借用的表内键。
 * @param value: 可选输出，接收借用的值。
 * @return 找到返回 true，否则返回 false。
 * @note 未找到时不修改输出参数。
 */
C_API bool c_hash_table_lookup (const CHashTable* table, const void* lookupKey, void** storedKey, void** value);
C_API bool c_hash_table_lookup_extended (const CHashTable* table, const void* lookupKey, void** storedKey,
                                         void** value);

/**
 * @brief 判断键是否存在。
 * @param table: 有效哈希表。
 * @param lookupKey: 查询键。
 * @return 存在返回 true，否则返回 false。
 */
C_API bool c_hash_table_contains (const CHashTable* table, const void* lookupKey);

/**
 * @brief 删除键值并执行析构。
 * @param table: 有效哈希表。
 * @param lookupKey: 查询键。
 * @return 删除成功返回 true，未找到返回 false。
 */
C_API bool c_hash_table_remove (CHashTable* table, const void* lookupKey);

/**
 * @brief 删除键值并转移其所有权。
 * @param table: 有效哈希表。
 * @param lookupKey: 查询键。
 * @param key: 可选输出，接收拥有型键。
 * @param value: 可选输出，接收拥有型值。
 * @return 找到并转移返回 true，未找到返回 false。
 * @note 未找到时不修改输出参数；未提供的输出仍由调用方负责避免泄漏。
 */
C_API bool c_hash_table_steal (CHashTable* table, const void* lookupKey, void** key, void** value);
C_API bool c_hash_table_steal_extended (CHashTable* table, const void* lookupKey, void** key, void** value);

/**
 * @brief 删除并析构全部键值。
 * @param table: 有效哈希表。
 */
C_API void c_hash_table_remove_all (CHashTable* table);

/**
 * @brief 清空哈希表但不析构键值。
 * @param table: 有效哈希表。
 * @note 调用前应通过其他方式保存需释放的键值。
 */
C_API void c_hash_table_steal_all (CHashTable* table);

/**
 * @brief 同步访问全部键值。
 * @param table: 有效哈希表。
 * @param visit: 非空访问回调。
 * @param userData: 调用方数据。
 * @note 回调期间不得读取或修改当前哈希表。
 */
C_API void c_hash_table_visit (CHashTable* table, CHashVisitFunc visit, void* userData);
C_API void c_hash_table_foreach (CHashTable* table, CHashVisitFunc visit, void* userData);

/**
 * @brief 查找首个满足谓词的条目。
 * @param table: 有效哈希表。
 * @param predicate: 非空谓词回调。
 * @param userData: 调用方数据。
 * @param key: 可选输出，接收借用键。
 * @param value: 可选输出，接收借用值。
 * @return 找到返回 true，否则返回 false。
 * @note 未找到时不修改输出参数；回调期间不得修改当前哈希表。
 */
C_API bool c_hash_table_find (CHashTable* table, CHashPredicateFunc predicate, void* userData, void** key,
                              void** value);

/**
 * @brief 删除并析构全部满足谓词的条目。
 * @param table: 有效哈希表。
 * @param predicate: 非空谓词回调。
 * @param userData: 调用方数据。
 * @return 删除的条目数。
 * @note 谓词期间不得修改当前哈希表。
 */
C_API size_t c_hash_table_remove_if (CHashTable* table, CHashPredicateFunc predicate, void* userData);
C_API size_t c_hash_table_foreach_remove (CHashTable* table, CHashPredicateFunc predicate, void* userData);

/**
 * @brief 删除但不析构全部满足谓词的条目。
 * @param table: 有效哈希表。
 * @param predicate: 非空谓词回调。
 * @param userData: 调用方数据。
 * @return 转移的条目数。
 * @note 谓词应在返回 true 前保存或处理需保留的键值。
 */
C_API size_t c_hash_table_steal_if (CHashTable* table, CHashPredicateFunc predicate, void* userData);
C_API size_t c_hash_table_foreach_steal (CHashTable* table, CHashPredicateFunc predicate, void* userData);

C_API CList* c_hash_table_get_keys (const CHashTable* table);
C_API CList* c_hash_table_get_values (const CHashTable* table);
C_API void** c_hash_table_get_keys_as_array (const CHashTable* table, size_t* length);

/**
 * @brief 深复制哈希表。
 * @param table: 有效来源表。
 * @param keyCopy: 可选键复制回调。
 * @param valueCopy: 可选值复制回调。
 * @param userData: 复制回调数据。
 * @param keyDestroy: 目标表的键析构回调。
 * @param valueDestroy: 目标表的值析构回调。
 * @return 新哈希表；失败返回 NULL 并设置 errno。
 * @note 来源拥有相应对象时必须提供复制回调；失败会回滚已复制对象。
 */
C_API CHashTable* c_hash_table_copy (const CHashTable* table, CCopyFunc keyCopy, CCopyFunc valueCopy, void* userData,
                                     CDestroyNotify keyDestroy, CDestroyNotify valueDestroy);

/**
 * @brief 按指针值计算哈希。
 * @param value: 指针值，不会被解引用。
 * @return 指针值对应的哈希码。
 */
C_API size_t c_direct_hash (const void* value);

/**
 * @brief 比较两个指针值。
 * @param left: 左侧指针值。
 * @param right: 右侧指针值。
 * @return 指针相同返回 true，否则返回 false。
 */
C_API bool c_direct_equal (const void* left, const void* right);

C_END_EXTERN_C

#endif
