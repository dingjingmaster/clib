#ifndef CLIB_PROCESS_H
#define CLIB_PROCESS_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CProcess CProcess;

/** @brief 启动进程；argv 包含 argc 个参数并以 NULL 结尾，argv[0] 通常为程序名。 */
C_API CProcess* c_process_spawn (const char* executable, const char* const* argv, size_t argc);

/** @brief 使用以 NULL 结尾的环境数组启动进程；envp 为 NULL 时继承当前环境。 */
C_API CProcess* c_process_spawn_with_environment (const char* executable, const char* const* argv, size_t argc,
                                                  const char* const* envp);

/** @brief 等待进程结束并返回平台无关退出码。 */
C_API int c_process_wait (CProcess* process, int* exitCode);

/** @brief 在 timeoutMs 毫秒内等待进程；超时返回 -1 并设置 ETIMEDOUT。 */
C_API int c_process_wait_timeout (CProcess* process, uint32_t timeoutMs, int* exitCode);

/** @brief 请求终止仍在运行的进程。 */
C_API int c_process_terminate (CProcess* process);

/** @brief 释放已等待完成的进程对象。 */
C_API bool c_process_free (CProcess* process);

C_END_EXTERN_C

#endif
