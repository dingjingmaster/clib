#ifndef CLIB_UNIX_H
#define CLIB_UNIX_H

#include <clib/macro.h>
#include <clib/source.h>
#include <clib/quark.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_UNIX_PIPE_END_READ = 0,
    C_UNIX_PIPE_END_WRITE = 1
} CUnixPipeEnd;

typedef bool (*CUnixFDSourceFunc) (int fd, short condition, void* userData);

C_API CQuark c_unix_error_quark (void);
C_API int    c_unix_open_pipe (int fds[2], int flags);
C_API int    c_unix_set_fd_nonblocking (int fd, bool nonblocking);
C_API int    c_unix_pipe_close (int fds[2], CUnixPipeEnd end);
C_API int    c_unix_fd_query_path (int fd, char** path);
/** @brief 创建绑定到全局默认 Context 的 Unix fd Source；fd 所有权仍归调用方。 */
C_API CSource* c_unix_fd_source_new (int fd, short condition);
/** @brief 添加 Unix fd Source；回调返回 false 时自动移除。 */
C_API uint32_t c_unix_fd_add_full (int priority, int fd, short condition, CUnixFDSourceFunc function, void* userData,
                                   CSourceDestroyNotify notify);
C_API uint32_t c_unix_fd_add (int fd, short condition, CUnixFDSourceFunc function, void* userData);
/** @brief 创建绑定到全局默认 Context 的 Unix signal Source。 */
C_API CSource* c_unix_signal_source_new (int signalNumber);
/** @brief 添加 Unix signal Source；回调返回 false 时自动移除。 */
C_API uint32_t c_unix_signal_add_full (int priority, int signalNumber, CSourceFunc function, void* userData,
                                       CSourceDestroyNotify notify);
C_API uint32_t c_unix_signal_add (int signalNumber, CSourceFunc function, void* userData);

C_END_EXTERN_C

#endif
