#ifndef CLIB_MAIN_LOOP_H
#define CLIB_MAIN_LOOP_H

#include <clib/context.h>
#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef struct _CMainLoop CMainLoop;

/** @brief 创建绑定到 Context 的主循环；Context 由调用方继续拥有。 */
C_API CMainLoop* c_main_loop_new (CContext* context);

/** @brief 阻塞运行循环，直到调用 c_main_loop_quit。 */
C_API bool c_main_loop_run (CMainLoop* loop);

/** @brief 请求循环退出；可从其他线程调用。 */
C_API bool c_main_loop_quit (CMainLoop* loop);

/** @brief 释放已停止的主循环。 */
C_API bool c_main_loop_free (CMainLoop* loop);

C_END_EXTERN_C

#endif
