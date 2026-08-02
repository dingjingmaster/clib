#ifndef CLIB_SOURCE_H
#define CLIB_SOURCE_H

#include <clib/context.h>
#include <clib/macro.h>
#include <clib/process.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CSource CSource;

typedef bool (*CSourceFunc) (void* userData);
typedef void (*CChildSourceFunc) (int exitCode, void* userData);

/** @brief 创建并投递一个可重复的 Idle Source。 */
C_API CSource* c_source_new_idle (CContext* context, CSourceFunc func, void* userData);

/** @brief 创建一个间隔到期后执行一次的 Timer Source。 */
C_API CSource* c_source_new_timeout (CContext* context, uint32_t timeoutMs, CSourceFunc func, void* userData);

/** @brief 创建按间隔重复触发的 Timer Source；回调返回 false 时停止。 */
C_API CSource* c_source_new_periodic (CContext* context, uint32_t intervalMs, CSourceFunc func, void* userData);

/** @brief 创建由进程信号触发的 Source；回调返回 false 时停止。 */
C_API CSource* c_source_new_signal (CContext* context, int signalNumber, CSourceFunc func, void* userData);

/** @brief 创建一个可读事件触发一次的 I/O Source；handle 所有权仍归调用方。 */
C_API CSource* c_source_new_readable (CContext* context, intptr_t handle, CSourceFunc func, void* userData);

/** @brief 创建一个可写事件触发一次的 I/O Source；handle 所有权仍归调用方。 */
C_API CSource* c_source_new_writable (CContext* context, intptr_t handle, CSourceFunc func, void* userData);

/** @brief 创建一个子进程结束触发一次的 Child Source；process 所有权仍归调用方。 */
C_API CSource* c_source_new_child (CContext* context, CProcess* process, CChildSourceFunc func, void* userData);

/** @brief 取消 Source 并释放调用方持有的引用。 */
C_API bool c_source_destroy (CSource* source);

C_END_EXTERN_C

#endif
