#ifndef CLIB_LIST_H
#define CLIB_LIST_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CList     CList;
typedef struct _CListNode CListNode;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建拥有型双链表。
 * @param destroy: 可选元素析构器。
 * @return 新链表；失败时返回 NULL。
 */
C_API CList* c_list_new (CDestroyNotify destroy);

/**
 * @brief 增加链表引用。
 * @param list: 有效链表。
 * @return 同一链表；参数无效返回 NULL。
 */
C_API CList* c_list_ref (CList* list);

/**
 * @brief 释放链表引用。
 * @param list: 链表，可以为 NULL。
 */
C_API void c_list_unref (CList* list);

/**
 * @brief 释放链表及剩余元素。
 * @param list: 链表，可以为 NULL。
 */
C_API void c_list_free (CList* list);

/**
 * @brief 获取元素数。
 * @param list: 有效链表。
 * @return 元素数。
 */
C_API size_t c_list_size (const CList* list);

/**
 * @brief 判断链表是否为空。
 * @param list: 有效链表。
 * @return 空链表返回 true。
 */
C_API bool c_list_is_empty (const CList* list);

/**
 * @brief 获取首元素。
 * @param list: 有效链表。
 * @return 借用首元素；空链表返回 NULL。
 */
C_API void* c_list_front (const CList* list);

/**
 * @brief 获取末元素。
 * @param list: 有效链表。
 * @return 借用末元素；空链表返回 NULL。
 */
C_API void* c_list_back (const CList* list);

/**
 * @brief 获取首节点。
 * @param list: 有效链表。
 * @return 借用首节点；空链表返回 NULL。
 */
C_API CListNode* c_list_front_node (const CList* list);

/**
 * @brief 获取末节点。
 * @param list: 有效链表。
 * @return 借用末节点；空链表返回 NULL。
 */
C_API CListNode* c_list_back_node (const CList* list);

/**
 * @brief 获取后继节点。
 * @param node: 有效节点。
 * @return 借用后继节点；末节点返回 NULL。
 */
C_API CListNode* c_list_node_next (const CListNode* node);

/**
 * @brief 获取前驱节点。
 * @param node: 有效节点。
 * @return 借用前驱节点；首节点返回 NULL。
 */
C_API CListNode* c_list_node_previous (const CListNode* node);

/**
 * @brief 获取节点元素。
 * @param node: 有效节点。
 * @return 借用元素，可以为 NULL。
 */
C_API void* c_list_node_data (const CListNode* node);

/**
 * @brief 在头部插入并接管元素。
 * @param list: 有效链表。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管。
 */
C_API int c_list_push_front (CList* list, void* value);

/**
 * @brief 在尾部插入并接管元素。
 * @param list: 有效链表。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管。
 */
C_API int c_list_push_back (CList* list, void* value);

/**
 * @brief 在节点前插入并接管元素。
 * @param list: 有效链表。
 * @param node: 属于 list 的节点。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管。
 */
C_API int c_list_insert_before (CList* list, CListNode* node, void* value);

/**
 * @brief 在节点后插入并接管元素。
 * @param list: 有效链表。
 * @param node: 属于 list 的节点。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管。
 */
C_API int c_list_insert_after (CList* list, CListNode* node, void* value);

/**
 * @brief 移除首节点并转移元素所有权。
 * @param list: 有效链表。
 * @return 首元素；空链表返回 NULL。
 */
C_API void* c_list_pop_front (CList* list);

/**
 * @brief 移除末节点并转移元素所有权。
 * @param list: 有效链表。
 * @return 末元素；空链表返回 NULL。
 */
C_API void* c_list_pop_back (CList* list);

/**
 * @brief 删除节点并析构元素。
 * @param list: 有效链表。
 * @param node: 属于 list 的节点。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_list_remove_node (CList* list, CListNode* node);

/**
 * @brief 移除节点并转移元素所有权。
 * @param list: 有效链表。
 * @param node: 属于 list 的节点。
 * @return 节点元素；失败返回 NULL。
 */
C_API void* c_list_steal_node (CList* list, CListNode* node);

/**
 * @brief 删除第一个相同指针元素。
 * @param list: 有效链表。
 * @param value: 匹配指针。
 * @return 删除成功返回 true。
 */
C_API bool c_list_remove (CList* list, const void* value);

/**
 * @brief 删除全部相同指针元素。
 * @param list: 有效链表。
 * @param value: 匹配指针。
 * @return 删除数量。
 */
C_API size_t c_list_remove_all (CList* list, const void* value);

/**
 * @brief 查找相同指针元素。
 * @param list: 有效链表。
 * @param value: 匹配指针。
 * @return 借用节点；未找到返回 NULL。
 */
C_API CListNode* c_list_find (const CList* list, const void* value);

/**
 * @brief 使用相等回调查找元素。
 * @param list: 有效链表。
 * @param value: 查找值。
 * @param equal: 相等回调。
 * @return 借用节点；未找到返回 NULL。
 */
C_API CListNode* c_list_find_with (const CList* list, const void* value, CEqualFunc equal);

/**
 * @brief 原地反转链表。
 * @param list: 有效链表。
 */
C_API void c_list_reverse (CList* list);

/**
 * @brief 清空链表并析构全部元素。
 * @param list: 有效链表。
 */
C_API void c_list_clear (CList* list);

/**
 * @brief 复制链表。
 * @param list: 来源链表。
 * @param copy: 可选复制回调。
 * @param userData: 回调数据。
 * @param destroy: 目标析构器。
 * @return 新链表；失败返回 NULL。
 */
C_API CList* c_list_copy (const CList* list, CCopyFunc copy, void* userData, CDestroyNotify destroy);

/**
 * @brief 同步遍历元素。
 * @param list: 有效链表。
 * @param visit: 遍历回调。
 * @param userData: 回调数据。
 * @note 回调期间不得结构性修改 list。
 */
C_API void c_list_visit (CList* list, CVisitFunc visit, void* userData);
C_API int  c_list_sort (CList* list, CCompareFunc compare);
C_API void c_list_foreach (CList* list, CVisitFunc visit, void* userData);

C_END_EXTERN_C

#endif
