#ifndef CLIB_SOURCE_H
#define CLIB_SOURCE_H

#include <clib/context.h>
#include <clib/macro.h>
#include <clib/poll.h>
#include <clib/process.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CSource CSource;
typedef void*           CSourcePollTag;
typedef intptr_t        CPid;

typedef bool (*CSourceFunc) (void* userData);
typedef void (*CChildSourceFunc) (int exitCode, void* userData);
typedef void (*CChildWatchFunc) (CPid pid, int exitCode, void* userData);
typedef bool (*CSourcePrepareFunc) (CSource* source, int64_t* timeoutUs, void* userData);
typedef bool (*CSourceCheckFunc) (CSource* source, void* userData);
typedef bool (*CSourceDispatchFunc) (CSource* source, void* userData);
typedef bool (*CSourceCallbackDispatchFunc) (CSource* source, CSourceFunc callback, void* callbackData, void* userData);
typedef void (*CSourceDestroyNotify) (void* userData);
typedef void (*CSourceDisposeFunc) (CSource* source, void* userData);
typedef void (*CSourceFinalizeFunc) (CSource* source, void* userData);
typedef void (*CSourceCallbackRefFunc) (void* callbackData);
typedef bool (*CSourceCallbackGetFunc) (void* callbackData, CSource* source, CSourceFunc* func, void** userData);

typedef struct
{
    CSourcePrepareFunc  prepare;
    CSourceCheckFunc    check;
    CSourceDispatchFunc dispatch;
    CSourceFinalizeFunc finalize;
} CSourceFuncs;

typedef struct
{
    CSourcePrepareFunc          prepare;
    CSourceCheckFunc            check;
    CSourceCallbackDispatchFunc dispatch;
    CSourceFinalizeFunc         finalize;
} CSourceCallbackSourceFuncs;

typedef struct
{
    CSourceCallbackRefFunc ref;
    CSourceCallbackRefFunc unref;
    CSourceCallbackGetFunc get;
} CSourceCallbackFuncs;

/** @brief 创建并投递一个可重复的 Idle Source。 */
C_API CSource* c_source_new_idle (CContext* context, CSourceFunc func, void* userData);
C_API CSource* c_source_new_idle_default (CSourceFunc func, void* userData);
C_API CSource* c_source_new_idle_once (CContext* context, CSourceFunc func, void* userData);
C_API CSource* c_source_new_idle_once_default (CSourceFunc func, void* userData);
C_API CSource* c_idle_source_new (void);
C_API uint32_t c_idle_add (CSourceFunc func, void* userData);
C_API uint32_t c_idle_add_once (CSourceFunc func, void* userData);
C_API uint32_t c_idle_add_full (int priority, CSourceFunc func, void* userData, CSourceDestroyNotify destroyNotify,
                                void* destroyData);

/** @brief 创建手动触发的 Custom Source；Source 只绑定创建时的单个 Context。 */
C_API CSource* c_source_new_custom (CContext* context, CSourceFunc func, void* userData);
C_API CSource* c_source_new_extended (CContext* context, CSourcePrepareFunc prepare, CSourceCheckFunc check,
                                      CSourceDispatchFunc dispatch, void* userData);
C_API CSource* c_source_new_extended_full (CContext* context, CSourcePrepareFunc prepare, CSourceCheckFunc check,
                                           CSourceDispatchFunc dispatch, void* userData,
                                           CSourceDestroyNotify destroyNotify);
C_API CSource* c_source_new_callback (CContext* context, const CSourceCallbackSourceFuncs* funcs, void* userData,
                                      CSourceDestroyNotify destroyNotify);
/** @brief 以 GLib 风格函数表创建 Source；函数表生命周期必须覆盖 Source 生命周期。 */
C_API CSource* c_source_new (CContext* context, const CSourceFuncs* funcs, void* userData);
C_API bool     c_source_set_funcs (CSource* source, const CSourceFuncs* funcs);
C_API bool     c_source_set_callback (CSource* source, CSourceFunc func, void* userData,
                                      CSourceDestroyNotify destroyNotify);
C_API bool     c_source_set_callback_indirect (CSource* source, void* callbackData,
                                               const CSourceCallbackFuncs* callbackFuncs);
/** @brief 统一查询 Extended Source 的 prepare/check 结果。 */
C_API bool      c_source_query (CSource* source, int64_t* timeoutUs, bool* ready);
C_API bool      c_source_prepare (CSource* source, int64_t* timeoutUs, bool* ready);
C_API bool      c_source_check (CSource* source, bool* ready);
C_API bool      c_source_attach (CSource* source);
C_API uint32_t  c_source_attach_to_context (CSource* source, CContext* context);
C_API bool      c_source_detach (CSource* source);
C_API CContext* c_source_get_context (const CSource* source);
C_API bool      c_source_is_attached (const CSource* source);
C_API bool      c_source_set_ready_time (CSource* source, int64_t readyTimeUs);
C_API bool      c_source_get_ready_time (const CSource* source, int64_t* readyTimeUs);
C_API bool      c_source_set_ready_time_ns (CSource* source, int64_t readyTimeNs);
C_API bool      c_source_get_ready_time_ns (const CSource* source, int64_t* readyTimeNs);
C_API bool      c_source_clear_ready_time (CSource* source);
C_API bool      c_source_set_can_recurse (CSource* source, bool canRecurse);
C_API bool      c_source_get_can_recurse (const CSource* source);
/** @brief 获取可轮询 Source 的句柄和事件；非 I/O Source 返回 ENOTSUP。 */
C_API bool           c_source_get_poll_fd (const CSource* source, CPollFd* pollFd);
C_API bool           c_source_add_poll (CSource* source, CPollFd* pollFd);
C_API bool           c_source_remove_poll (CSource* source, CPollFd* pollFd);
C_API CSourcePollTag c_source_add_unix_fd (CSource* source, int fd, short events);
C_API void           c_source_modify_unix_fd (CSource* source, CSourcePollTag tag, short events);
C_API bool           c_source_query_unix_fd (CSource* source, CSourcePollTag tag, short* revents);
C_API void           c_source_remove_unix_fd (CSource* source, CSourcePollTag tag);
C_API bool           c_source_add_child_source (CSource* source, CSource* child);
C_API bool           c_source_remove_child_source (CSource* source, CSource* child);

/** @brief 创建由 Poll 事件触发一次的 Source；handle 所有权仍归调用方。 */
C_API CSource* c_source_new_poll (CContext* context, intptr_t handle, short events, CSourceFunc func, void* userData);
C_API CSource* c_source_new_poll_default (intptr_t handle, short events, CSourceFunc func, void* userData);

/** @brief 投递一次 Custom Source dispatch；不会自动轮询或重复触发。 */
C_API bool c_source_trigger (CSource* source);

/** @brief 创建一个间隔到期后执行一次的 Timer Source。 */
C_API CSource* c_source_new_timeout (CContext* context, uint32_t timeoutMs, CSourceFunc func, void* userData);
C_API CSource* c_source_new_timeout_default (uint32_t timeoutMs, CSourceFunc func, void* userData);
C_API CSource* c_source_new_timeout_ns (CContext* context, uint64_t timeoutNs, CSourceFunc func, void* userData);
C_API CSource* c_source_new_timeout_ns_default (uint64_t timeoutNs, CSourceFunc func, void* userData);
C_API CSource* c_source_new_timeout_seconds (CContext* context, uint32_t timeoutSeconds, CSourceFunc func,
                                             void* userData);
C_API CSource* c_source_new_timeout_seconds_default (uint32_t timeoutSeconds, CSourceFunc func, void* userData);
C_API CSource* c_timeout_source_new (uint32_t timeoutMs);
C_API CSource* c_timeout_source_new_ns (uint64_t timeoutNs);
C_API CSource* c_timeout_source_new_seconds (uint32_t timeoutSeconds);
C_API uint32_t c_timeout_add (uint32_t timeoutMs, CSourceFunc func, void* userData);
C_API uint32_t c_timeout_add_seconds (uint32_t timeoutSeconds, CSourceFunc func, void* userData);
C_API uint32_t c_timeout_add_full (int priority, uint32_t timeoutMs, CSourceFunc func, void* userData,
                                   CSourceDestroyNotify destroyNotify, void* destroyData);
C_API uint32_t c_timeout_add_once (uint32_t timeoutMs, CSourceFunc func, void* userData);
C_API uint32_t c_timeout_add_seconds_full (int priority, uint32_t timeoutSeconds, CSourceFunc func, void* userData,
                                           CSourceDestroyNotify destroyNotify, void* destroyData);
C_API uint32_t c_timeout_add_seconds_once (uint32_t timeoutSeconds, CSourceFunc func, void* userData);

/** @brief 创建按间隔重复触发的 Timer Source；回调返回 false 时停止。 */
C_API CSource* c_source_new_periodic (CContext* context, uint32_t intervalMs, CSourceFunc func, void* userData);
C_API CSource* c_source_new_periodic_default (uint32_t intervalMs, CSourceFunc func, void* userData);

/** @brief 创建由进程信号触发的 Source；回调返回 false 时停止。 */
C_API CSource* c_source_new_signal (CContext* context, int signalNumber, CSourceFunc func, void* userData);

/** @brief 创建一个可读事件触发一次的 I/O Source；handle 所有权仍归调用方。 */
C_API CSource* c_source_new_readable (CContext* context, intptr_t handle, CSourceFunc func, void* userData);
C_API CSource* c_source_new_readable_default (intptr_t handle, CSourceFunc func, void* userData);

/** @brief 创建一个可写事件触发一次的 I/O Source；handle 所有权仍归调用方。 */
C_API CSource* c_source_new_writable (CContext* context, intptr_t handle, CSourceFunc func, void* userData);
C_API CSource* c_source_new_writable_default (intptr_t handle, CSourceFunc func, void* userData);

/** @brief 创建一个子进程结束触发一次的 Child Source；process 所有权仍归调用方。 */
C_API CSource* c_source_new_child (CContext* context, CProcess* process, CChildSourceFunc func, void* userData);
C_API CSource* c_source_new_child_default (CProcess* process, CChildSourceFunc func, void* userData);
C_API CSource* c_child_watch_source_new (CContext* context, CPid pid, CChildWatchFunc func, void* userData);
C_API CSource* c_child_watch_pid_source_new (CPid pid);
C_API uint32_t c_child_watch_add (CProcess* process, CChildSourceFunc func, void* userData);
C_API uint32_t c_child_watch_add_full (int priority, CProcess* process, CChildSourceFunc func, void* userData,
                                       CSourceDestroyNotify destroyNotify, void* destroyData);
C_API uint32_t c_child_watch_pid_add (CPid pid, CChildWatchFunc func, void* userData);
C_API uint32_t c_child_watch_pid_add_full (int priority, CPid pid, CChildWatchFunc func, void* userData,
                                           CSourceDestroyNotify destroyNotify, void* destroyData);

/**
 * @brief 取消 Source 并释放调用方持有的引用。
 * @note 周期/Signal Source 的回调执行期间可以由其他线程调用；不要从该回调自身调用此函数。
 *       Context 必须保持有效直到该函数返回；当前没有 attach/detach 或跨 Context 迁移语义。
 */
C_API bool      c_source_destroy (CSource* source);
C_API bool      c_source_is_destroyed (const CSource* source);
C_API uint32_t  c_source_get_id (const CSource* source);
C_API bool      c_source_destroy_with_id (CSource* source, uint32_t id);
C_API bool      c_source_destroy_by_id (uint32_t id);
C_API bool      c_source_remove (uint32_t id);
C_API bool      c_source_remove_by_user_data (void* userData);
C_API bool      c_source_remove_by_funcs_user_data (const CSourceFuncs* funcs, void* userData);
C_API CSource*  c_source_ref (CSource* source);
C_API void      c_source_unref (CSource* source);
C_API CSource*  c_source_get_current (void);
C_API CSource*  c_context_find_source_by_id (CContext* context, uint32_t id);
C_API CSource*  c_context_find_source_by_user_data (CContext* context, void* userData);
C_API CSource*  c_context_find_source_by_funcs_user_data (CContext* context, const CSourceFuncs* funcs, void* userData);
C_API bool      c_source_set_name (CSource* source, const char* name);
C_API bool      c_source_set_static_name (CSource* source, const char* name);
C_API bool      c_source_set_name_by_id (uint32_t id, const char* name);
C_API bool      c_source_get_name (const CSource* source, const char** name);
C_API bool      c_source_get_time (CSource* source, int64_t* timeUs);
C_API bool      c_source_get_time_ns (CSource* source, uint64_t* timeNs);
C_API CContext* c_source_dup_context (const CSource* source);
C_API bool      c_source_set_dispose_function (CSource* source, CSourceDisposeFunc dispose, void* userData);

/**
 * @brief 设置 Source 后续投递到 Context 的优先级。
 * @param source: 有效 Source。
 * @param priority: 数值越小越先执行；默认值为 0。
 * @return 成功返回 true；参数无效返回 false 并设置 EINVAL。
 * @note 只影响尚未进入 Context 队列的后续投递；已入队任务和正在执行的回调不变。
 */
C_API bool c_source_set_priority (CSource* source, int priority);
/** @brief 获取 Source 当前优先级。 */
C_API bool c_source_get_priority (const CSource* source, int* priority);
C_API bool c_idle_remove_by_data (void* userData);

C_END_EXTERN_C

#endif
