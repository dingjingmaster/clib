#ifndef CLIB_MAIN_LOOP_H
#define CLIB_MAIN_LOOP_H

#include <clib/context.h>
#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CMainLoop CMainLoop;

/** @brief 创建绑定到 Context 的主循环；Context 由调用方继续拥有。 */
C_API CMainLoop* c_main_loop_new (CContext* context);
C_API CMainLoop* c_main_loop_ref (CMainLoop* loop);
C_API void       c_main_loop_unref (CMainLoop* loop);
C_API CContext*  c_main_loop_get_context (const CMainLoop* loop);
C_API bool       c_main_loop_is_running (const CMainLoop* loop);

/** @brief 阻塞运行循环，直到调用 c_main_loop_quit。 */
C_API bool c_main_loop_run (CMainLoop* loop);

/**
 * @brief 在限定总时间内运行循环。
 * @param loop: 有效主循环。
 * @param timeoutMs: 最长运行毫秒数；0 表示执行一次非阻塞检查。
 * @return 收到 quit 返回 0；超时或等待失败返回 -1 并设置 errno。
 * @note 超时不会释放 Loop，调用方仍可继续运行或显式 quit/free。
 */
C_API int c_main_loop_run_timeout (CMainLoop* loop, uint32_t timeoutMs);

/** @brief 请求循环退出；可从其他线程调用。 */
C_API bool c_main_loop_quit (CMainLoop* loop);

/** @brief 释放已停止的主循环。 */
C_API bool c_main_loop_free (CMainLoop* loop);

C_END_EXTERN_C

#endif
