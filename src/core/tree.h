#ifndef CLIB_TREE_H
#define CLIB_TREE_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CTree     CTree;
typedef struct _CTreeNode CTreeNode;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 按键升序访问树条目的回调函数。
 * @param key: 当前借用键。
 * @param value: 当前借用值。
 * @param userData: 调用方数据。
 * @return 返回 true 停止访问，否则返回 false。
 */
typedef bool (*CTreeVisitFunc) (void* key, void* value, void* userData);

/**
 * @brief 创建拥有型有序树。
 * @param compare: 非空键比较回调。
 * @param keyDestroy: 可选键析构回调。
 * @param valueDestroy: 可选值析构回调。
 * @return 新树；失败返回 NULL 并设置 errno。
 */
C_API CTree* c_tree_new (CCompareFunc compare, CDestroyNotify keyDestroy, CDestroyNotify valueDestroy);
C_API CTree* c_tree_ref (CTree* tree);
C_API void   c_tree_unref (CTree* tree);

/**
 * @brief 释放树及其全部键值。
 * @param tree: 树，可以为 NULL。
 */
C_API void c_tree_free (CTree* tree);

/**
 * @brief 获取树中的条目数。
 * @param tree: 有效树。
 * @return 条目数；参数无效时返回 0 并设置 errno。
 */
C_API size_t c_tree_size (const CTree* tree);

/**
 * @brief 判断树是否为空。
 * @param tree: 有效树。
 * @return 空树返回 true，否则返回 false；参数无效时返回 false 并设置 errno。
 */
C_API bool c_tree_is_empty (const CTree* tree);

/**
 * @brief 获取 AVL 树高度。
 * @param tree: 有效树。
 * @return 空树返回 0，否则返回根节点高度；参数无效时返回 0 并设置 errno。
 */
C_API size_t c_tree_height (const CTree* tree);

/**
 * @brief 清空树并析构全部键值。
 * @param tree: 有效树。
 */
C_API void c_tree_clear (CTree* tree);

/**
 * @brief 插入键值；等价键存在时保留原键并替换值。
 * @param tree: 有效树。
 * @param key: 成功时接管的键；等价键存在时析构该传入键。
 * @param value: 成功时接管的值。
 * @param inserted: 可选输出，接收是否新增条目。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 分配失败时不接管 key 或 value，并保持树不变。
 */
C_API int c_tree_insert (CTree* tree, void* key, void* value, bool* inserted);

/**
 * @brief 插入键值；等价键存在时替换原键和值。
 * @param tree: 有效树。
 * @param key: 成功时接管的键。
 * @param value: 成功时接管的值。
 * @param inserted: 可选输出，接收是否新增条目。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 分配失败时不接管 key 或 value，并保持树不变。
 */
C_API int c_tree_replace (CTree* tree, void* key, void* value, bool* inserted);

/**
 * @brief 查找键并取得树内原键和值。
 * @param tree: 有效树。
 * @param lookupKey: 查询键。
 * @param storedKey: 可选输出，接收借用的树内键。
 * @param value: 可选输出，接收借用的值。
 * @return 找到返回 true，否则返回 false。
 * @note 未找到或参数无效时不修改输出参数；参数无效时设置 errno。
 */
C_API bool c_tree_lookup (const CTree* tree, const void* lookupKey, void** storedKey, void** value);

/**
 * @brief 判断键是否存在。
 * @param tree: 有效树。
 * @param lookupKey: 查询键。
 * @return 存在返回 true，否则返回 false；参数无效时返回 false 并设置 errno。
 */
C_API bool c_tree_contains (const CTree* tree, const void* lookupKey);

/**
 * @brief 删除匹配条目并析构键值。
 * @param tree: 有效树。
 * @param lookupKey: 查询键。
 * @return 删除成功返回 true；未找到或参数无效时返回 false。
 * @note 参数无效时设置 errno；析构回调在树状态提交后执行。
 */
C_API bool c_tree_remove (CTree* tree, const void* lookupKey);

/**
 * @brief 删除匹配条目并转移键值所有权。
 * @param tree: 有效树。
 * @param lookupKey: 查询键。
 * @param key: 可选输出，接收拥有型原键。
 * @param value: 可选输出，接收拥有型值。
 * @return 删除成功返回 true；未找到或参数无效时返回 false。
 * @note 未找到或参数无效时不修改输出；参数无效时设置 errno。
 */
C_API bool c_tree_steal (CTree* tree, const void* lookupKey, void** key, void** value);

/**
 * @brief 按键升序访问全部条目。
 * @param tree: 有效树。
 * @param visit: 非空访问回调。
 * @param userData: 传给回调的数据。
 * @return 回调要求提前停止时返回 true，否则返回 false。
 * @note 回调期间不得修改当前树；参数无效时返回 false 并设置 errno。
 */
C_API bool       c_tree_visit (CTree* tree, CTreeVisitFunc visit, void* userData);
C_API CTreeNode* c_tree_node_first (const CTree* tree);
C_API CTreeNode* c_tree_node_last (const CTree* tree);
C_API CTreeNode* c_tree_node_next (const CTreeNode* node);
C_API CTreeNode* c_tree_node_previous (const CTreeNode* node);
C_API CTreeNode* c_tree_lookup_node (const CTree* tree, const void* lookupKey);
C_API CTreeNode* c_tree_lower_bound_node (const CTree* tree, const void* lookupKey);
C_API CTreeNode* c_tree_upper_bound_node (const CTree* tree, const void* lookupKey);
C_API void*      c_tree_node_key (const CTreeNode* node);
C_API void*      c_tree_node_value (const CTreeNode* node);

C_END_EXTERN_C

#endif
