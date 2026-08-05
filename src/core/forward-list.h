#ifndef CLIB_FORWARD_LIST_H
#define CLIB_FORWARD_LIST_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CForwardList     CForwardList;
typedef struct _CForwardListNode CForwardListNode;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建拥有型单链表。
 * @param destroy: 可选元素析构器。
 * @return 新链表；失败时返回 NULL。
 */
C_API CForwardList* c_forward_list_new (CDestroyNotify destroy);

/**
 * @brief 释放链表及其剩余元素。
 * @param list: 链表，可以为 NULL。
 */
C_API void          c_forward_list_free (CForwardList* list);
C_API CForwardList* c_forward_list_ref (CForwardList* list);
C_API void          c_forward_list_unref (CForwardList* list);

/**
 * @brief 获取元素数。
 * @param list: 有效链表。
 * @return 元素数。
 */
C_API size_t c_forward_list_size (const CForwardList* list);

/**
 * @brief 判断链表是否为空。
 * @param list: 有效链表。
 * @return 空链表返回 true，否则返回 false。
 */
C_API bool c_forward_list_is_empty (const CForwardList* list);

/**
 * @brief 获取首元素。
 * @param list: 有效链表。
 * @return 借用元素；空链表返回 NULL。
 */
C_API void* c_forward_list_front (const CForwardList* list);

/**
 * @brief 获取首节点。
 * @param list: 有效链表。
 * @return 借用节点；空链表返回 NULL。
 */
C_API CForwardListNode* c_forward_list_front_node (const CForwardList* list);

/**
 * @brief 获取后继节点。
 * @param node: 有效节点。
 * @return 借用后继节点；末节点返回 NULL。
 */
C_API CForwardListNode* c_forward_list_node_next (const CForwardListNode* node);

/**
 * @brief 获取节点元素。
 * @param node: 有效节点。
 * @return 借用元素，可以为 NULL。
 */
C_API void* c_forward_list_node_data (const CForwardListNode* node);

/**
 * @brief 在头部插入并接管元素。
 * @param list: 有效链表。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管 value。
 */
C_API int c_forward_list_push_front (CForwardList* list, void* value);

/**
 * @brief 在尾部插入并接管元素。
 * @param list: 有效链表。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管 value。
 */
C_API int c_forward_list_push_back (CForwardList* list, void* value);

/**
 * @brief 在指定节点后插入并接管元素。
 * @param list: 有效链表。
 * @param node: 属于 list 的有效节点。
 * @param value: 元素，可以为 NULL。
 * @return 成功返回 0；失败返回 -1 且不接管 value。
 */
C_API int c_forward_list_insert_after (CForwardList* list, CForwardListNode* node, void* value);

/**
 * @brief 移除首节点并转移元素所有权。
 * @param list: 有效链表。
 * @return 首元素；空链表返回 NULL。
 */
C_API void* c_forward_list_pop_front (CForwardList* list);

/**
 * @brief 删除指定节点并析构元素。
 * @param list: 有效链表。
 * @param node: 属于 list 的有效节点。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_forward_list_remove_node (CForwardList* list, CForwardListNode* node);

/**
 * @brief 移除指定节点并转移元素所有权。
 * @param list: 有效链表。
 * @param node: 属于 list 的有效节点。
 * @return 节点元素；失败返回 NULL 并设置 errno。
 */
C_API void* c_forward_list_steal_node (CForwardList* list, CForwardListNode* node);

/**
 * @brief 删除第一个相同指针元素。
 * @param list: 有效链表。
 * @param value: 需要匹配的指针。
 * @return 删除成功返回 true，未找到返回 false。
 */
C_API bool c_forward_list_remove (CForwardList* list, const void* value);

/**
 * @brief 删除全部相同指针元素。
 * @param list: 有效链表。
 * @param value: 需要匹配的指针。
 * @return 删除的元素数量。
 */
C_API size_t c_forward_list_remove_all (CForwardList* list, const void* value);

/**
 * @brief 查找相同指针元素。
 * @param list: 有效链表。
 * @param value: 需要匹配的指针。
 * @return 借用节点；未找到返回 NULL。
 */
C_API CForwardListNode* c_forward_list_find (const CForwardList* list, const void* value);

/**
 * @brief 使用相等回调查找元素。
 * @param list: 有效链表。
 * @param value: 查找值。
 * @param equal: 相等回调。
 * @return 借用节点；未找到返回 NULL。
 */
C_API CForwardListNode* c_forward_list_find_with (const CForwardList* list, const void* value, CEqualFunc equal);

/**
 * @brief 原地反转链表。
 * @param list: 有效链表。
 */
C_API void c_forward_list_reverse (CForwardList* list);

/**
 * @brief 清空链表并析构全部元素。
 * @param list: 有效链表。
 */
C_API void c_forward_list_clear (CForwardList* list);

/**
 * @brief 复制链表。
 * @param list: 来源链表。
 * @param copy: 可选复制回调。
 * @param userData: 回调数据。
 * @param destroy: 目标元素析构器。
 * @return 新链表；失败返回 NULL 并回收已复制元素。
 */
C_API CForwardList* c_forward_list_copy (const CForwardList* list, CCopyFunc copy, void* userData,
                                         CDestroyNotify destroy);

/**
 * @brief 同步遍历链表元素。
 * @param list: 有效链表。
 * @param visit: 遍历回调。
 * @param userData: 回调数据。
 * @note 回调期间不得结构性修改 list。
 */
C_API void c_forward_list_visit (CForwardList* list, CVisitFunc visit, void* userData);
C_API int  c_forward_list_sort (CForwardList* list, CCompareFunc compare);
C_API void c_forward_list_foreach (CForwardList* list, CVisitFunc visit, void* userData);

C_END_EXTERN_C

#endif
