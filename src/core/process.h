#ifndef CLIB_PROCESS_H
#define CLIB_PROCESS_H

#include <clib/macro.h>
#include <clib/quark.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_SPAWN_ERROR_FAILED = 1,
    C_SPAWN_ERROR_FORK,
    C_SPAWN_ERROR_READ,
    C_SPAWN_ERROR_CHDIR,
    C_SPAWN_ERROR_ACCES,
    C_SPAWN_ERROR_NOEXEC,
    C_SPAWN_ERROR_NOT_FOUND
} CSpawnError;

C_API CQuark c_spawn_error_quark (void);
C_API CQuark c_spawn_exit_error_quark (void);
C_API CSpawnError c_spawn_error_from_errno (int errorNumber);

/**
 * @brief 将平台 wait status 转换为平台无关退出码。
 * @return 成功返回 0；无效 status 返回 -1 并设置 errno。
 */
C_API int c_spawn_check_wait_status (int waitStatus, int* exitCode);

typedef struct _CProcess      CProcess;
typedef struct _CProcessOwner CProcessOwner;

/** @brief 启动进程；argv 包含 argc 个参数并以 NULL 结尾，argv[0] 通常为程序名。 */
C_API CProcess* c_process_spawn (const char* executable, const char* const* argv, size_t argc);

/** @brief 使用以 NULL 结尾的环境数组启动进程；envp 为 NULL 时继承当前环境。 */
C_API CProcess* c_process_spawn_with_environment (const char* executable, const char* const* argv, size_t argc,
                                                  const char* const* envp);

/** @brief 在指定工作目录启动进程；workingDirectory 为 NULL 时保持当前目录。 */
C_API CProcess* c_process_spawn_with_directory (const char* executable, const char* const* argv, size_t argc,
                                                const char* const* envp, const char* workingDirectory);

/** @brief 按 PATH 搜索可执行文件并启动进程；自定义环境中的 PATH 优先。 */
C_API CProcess* c_process_spawn_search_path (const char* executable, const char* const* argv, size_t argc,
                                             const char* const* envp);

/** @brief 使用 stdin/stdout 管道启动进程；envp 为 NULL 时继承当前环境。 */
C_API CProcess* c_process_spawn_with_pipes (const char* executable, const char* const* argv, size_t argc,
                                            const char* const* envp);

/** @brief 在指定工作目录启动带 stdin/stdout/stderr 管道的进程。 */
C_API CProcess* c_process_spawn_with_pipes_directory (const char* executable, const char* const* argv, size_t argc,
                                                      const char* const* envp, const char* workingDirectory);

/** @brief 按 PATH 搜索可执行文件并启动带标准管道的进程。 */
C_API CProcess* c_process_spawn_search_path_with_pipes (const char* executable, const char* const* argv, size_t argc,
                                                        const char* const* envp);

/**
 * @brief 同步运行进程并收集 stdout/stderr。
 * @param workingDirectory: 工作目录；NULL 表示当前目录。
 * @param executable: 可执行文件路径或名称。
 * @param argv: NUL 终止参数数组，包含 argc 个参数。
 * @param argc: 参数数量。
 * @param envp: NUL 终止环境数组；NULL 表示继承当前环境。
 * @param stdoutData: 可选，接收 stdout 拥有型缓冲，使用 c_free() 释放。
 * @param stdoutSize: 可选，接收 stdout 字节数。
 * @param stderrData: 可选，接收 stderr 拥有型缓冲，使用 c_free() 释放。
 * @param stderrSize: 可选，接收 stderr 字节数。
 * @param exitCode: 可选，接收平台无关退出码。
 * @return 成功启动并等待完成返回 0；失败返回 -1 并设置 errno。
 */
C_API int c_spawn_sync (const char* workingDirectory, const char* executable, const char* const* argv, size_t argc,
                        const char* const* envp, char** stdoutData, size_t* stdoutSize, char** stderrData,
                        size_t* stderrSize, int* exitCode);

/** @brief 解析命令行、同步运行并返回退出码。 */
C_API int c_spawn_command_line_sync (const char* commandLine, int* exitCode);

/** @brief 异步启动进程并创建 stdin/stdout/stderr 管道。 */
C_API CProcess* c_spawn_async_with_pipes (const char* workingDirectory, const char* executable,
                                          const char* const* argv, size_t argc, const char* const* envp);

/** @brief 异步启动进程，并将子进程标准流重定向到调用方提供的文件描述符；-1 表示继承。 */
C_API CProcess* c_spawn_async_with_fds (const char* workingDirectory, const char* executable, const char* const* argv,
                                        size_t argc, const char* const* envp, int stdinFd, int stdoutFd,
                                        int stderrFd);

/** @brief 解析命令行并异步运行；返回的进程对象由调用者 wait/free。 */
C_API CProcess* c_spawn_command_line_async (const char* commandLine);

/** @brief 向已创建管道的子进程 stdin 写入数据。 */
C_API int c_process_write_stdin (CProcess* process, const void* data, size_t size, size_t* transferred);

/** @brief 从已创建管道的子进程 stdout 读取数据。 */
C_API int c_process_read_stdout (CProcess* process, void* data, size_t size, size_t* transferred);

/** @brief 从已创建管道的子进程 stderr 读取数据。 */
C_API int c_process_read_stderr (CProcess* process, void* data, size_t size, size_t* transferred);

/** @brief 在限定时间内从子进程 stdout 管道读取数据；无数据超时返回 ETIMEDOUT，EOF 返回 0 字节。 */
C_API int c_process_read_stdout_timeout (CProcess* process, void* data, size_t size, size_t* transferred,
                                         uint32_t timeoutMs);

/** @brief 在限定时间内从子进程 stderr 管道读取数据；无数据超时返回 ETIMEDOUT，EOF 返回 0 字节。 */
C_API int c_process_read_stderr_timeout (CProcess* process, void* data, size_t size, size_t* transferred,
                                         uint32_t timeoutMs);

/** @brief 关闭子进程 stdin 管道，可以重复调用；会等待同一进程的当前管道操作完成。 */
C_API bool c_process_close_stdin (CProcess* process);

/** @brief 关闭子进程 stdout 管道，可以重复调用；会等待同一进程的当前管道操作完成。 */
C_API bool c_process_close_stdout (CProcess* process);

/** @brief 关闭子进程 stderr 管道，可以重复调用；会等待同一进程的当前管道操作完成。 */
C_API bool c_process_close_stderr (CProcess* process);

/** @brief 等待进程结束并返回平台无关退出码。 */
C_API int c_process_wait (CProcess* process, int* exitCode);

/** @brief 在 timeoutMs 毫秒内等待进程；超时返回 -1 并设置 ETIMEDOUT。 */
C_API int c_process_wait_timeout (CProcess* process, uint32_t timeoutMs, int* exitCode);

/**
 * @brief 并发等待进程结束并返回共享的退出码。
 * @note 多个调用者可以并发调用本函数；只会有一个调用者回收子进程，其他调用者取得同一退出码。
 *       本函数不可与 wait()/wait_timeout()/is_running() 混用或并发调用。
 */
C_API int c_process_wait_shared (CProcess* process, int* exitCode);

/**
 * @brief 在调用者自己的超时预算内并发等待并返回共享退出码。
 * @param timeoutMs: 从本次调用开始计算的单调毫秒预算。
 * @note 多个调用者可以并发调用；超时只结束当前调用，不取消其他等待者。
 *       本函数不可与 wait()/wait_timeout()/is_running() 混用或并发调用。
 */
C_API int c_process_wait_shared_timeout (CProcess* process, uint32_t timeoutMs, int* exitCode);

/** @brief 请求终止仍在运行的进程；可与 is_running() 或 wait() 并发调用。 */
C_API int c_process_terminate (CProcess* process);

/**
 * @brief 查询进程是否仍在运行。
 * @param process: 有效进程对象。
 * @return 仍运行返回 true；已退出或已 wait 返回 false。
 * @note 查询不终止进程、不释放对象、不改变管道所有权；可与 terminate() 并发调用；
 *       不可与 wait()/wait_timeout() 并发调用；已观察到的退出码仍可由 wait 返回。
 */
C_API bool c_process_is_running (CProcess* process);

/** @brief 释放已等待完成的进程对象。 */
C_API bool c_process_free (CProcess* process);

/**
 * @brief 启动由库负责后台回收的无管道进程。
 * @param executable: 可执行文件路径。
 * @param argv: 包含 argc 个参数并以 NULL 结尾的参数数组。
 * @param argc: 参数数量。
 * @param envp: 以 NULL 结尾的环境数组；为 NULL 时继承当前环境。
 * @param workingDirectory: 工作目录；为 NULL 时保持当前目录。
 * @return 新的 owning 进程对象；失败返回 NULL 并设置 errno。
 * @note 不改变 CProcess 的 wait/free 和 Child Source 借用语义；首轮不创建管道。
 */
C_API CProcessOwner* c_process_owner_spawn (const char* executable, const char* const* argv, size_t argc,
                                            const char* const* envp, const char* workingDirectory);

/**
 * @brief 启动由库负责回收的 owning 进程组。
 * @return POSIX 返回进程组 owner；Windows 或不支持的平台返回 NULL 并设置 ENOTSUP。
 * @note 进程组能力是显式 opt-in，不改变普通 owning spawn 或 CProcess 的终止语义。
 */
C_API CProcessOwner* c_process_owner_spawn_group (const char* executable, const char* const* argv, size_t argc,
                                                  const char* const* envp, const char* workingDirectory);

/** @brief 等待 owning 进程结束并返回平台无关退出码。 */
C_API int c_process_owner_wait (CProcessOwner* owner, int* exitCode);

/** @brief 在 timeoutMs 毫秒内等待 owning 进程；超时返回 -1 并设置 ETIMEDOUT。 */
C_API int c_process_owner_wait_timeout (CProcessOwner* owner, uint32_t timeoutMs, int* exitCode);

/** @brief 请求终止 owning 进程；回收线程仍负责最终 wait。 */
C_API int c_process_owner_terminate (CProcessOwner* owner);

/**
 * @brief 终止（如仍在运行）、等待、join 回收线程并释放 owning 进程。
 * @return 成功释放返回 true；回收或句柄关闭失败返回 false。
 */
C_API bool c_process_owner_free (CProcessOwner* owner);

C_END_EXTERN_C

#endif
