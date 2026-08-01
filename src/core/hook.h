#ifndef CLIB_HOOK_H
#define CLIB_HOOK_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CHook     CHook;
typedef struct _CHookList CHookList;
/* NOLINTEND(bugprone-reserved-identifier) */

typedef void (*CHookFunc) (CHook* hook, void* data, void* userData);
typedef bool (*CHookCheckFunc) (CHook* hook, void* data, void* userData);

/**
 * @brief 创建空 Hook 列表。
 * @return 新列表；分配失败返回 NULL 并设置 errno。
 */
C_API CHookList* c_hook_list_new (void);

/**
 * @brief 释放 Hook 列表和剩余 Hook。
 * @param list: Hook 列表，可以为 NULL。
 */
C_API void c_hook_list_free (CHookList* list);

/**
 * @brief 追加一个 Hook。
 * @param list: 有效 Hook 列表。
 * @param data: 回调接收的数据。
 * @param destroy: Hook 数据析构回调，可为 NULL。
 * @param func: 普通调用回调，不可为 NULL。
 * @param userData: 原样传给 func 的用户数据。
 * @return 列表借用的 Hook；参数或分配失败返回 NULL。
 */
C_API CHook* c_hook_append (CHookList* list, void* data, CDestroyNotify destroy, CHookFunc func, void* userData);

/**
 * @brief 追加一个检查型 Hook。
 * @param list: 有效 Hook 列表。
 * @param data: 回调接收的数据。
 * @param destroy: Hook 数据析构回调，可为 NULL。
 * @param func: 检查回调，不可为 NULL。
 * @param userData: 原样传给 func 的用户数据。
 * @return 列表借用的 Hook；参数或分配失败返回 NULL。
 */
C_API CHook* c_hook_append_check (CHookList* list, void* data, CDestroyNotify destroy, CHookCheckFunc func,
                                  void* userData);

/**
 * @brief 获取 Hook 的稳定列表内 ID。
 * @param hook: 有效 Hook。
 * @return 非零 ID；参数无效返回 0 并设置 errno。
 */
C_API uint64_t c_hook_id (const CHook* hook);

/**
 * @brief 增加 Hook 的调用方引用。
 * @param hook: 有效 Hook。
 * @return 增加引用后的 Hook；参数无效返回 NULL 并设置 errno。
 */
C_API CHook* c_hook_ref (CHook* hook);

/**
 * @brief 释放调用方持有的 Hook 引用。
 * @param hook: 可以为 NULL。
 */
C_API void c_hook_unref (CHook* hook);

/**
 * @brief 按 ID 摘除 Hook。
 * @param list: 有效 Hook 列表。
 * @param id: Hook ID。
 * @return 成功返回 0；参数无效返回 -1；不存在的 ID 视为成功。
 * @note 摘除后在调用栈或外部引用结束前延迟释放。
 */
C_API int c_hook_destroy (CHookList* list, uint64_t id);

/**
 * @brief 调用列表中当前有效的 Hook。
 * @param list: 有效 Hook 列表。
 * @param mayRecurse: 是否允许当前回调嵌套调用同一列表。
 * @return 成功返回 0；参数无效返回 -1。
 */
C_API int c_hook_list_invoke (CHookList* list, bool mayRecurse);

/**
 * @brief 调用列表中的检查型 Hook，返回 false 的 Hook 会被摘除。
 * @param list: 有效 Hook 列表。
 * @param mayRecurse: 是否允许当前回调嵌套调用同一列表。
 * @return 成功返回 0；参数无效返回 -1。
 * @note 普通 Hook 在此调用中跳过。
 */
C_API int c_hook_list_invoke_check (CHookList* list, bool mayRecurse);

C_END_EXTERN_C

#endif
