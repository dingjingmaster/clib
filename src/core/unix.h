#ifndef CLIB_UNIX_H
#define CLIB_UNIX_H

#include <clib/macro.h>
#include <clib/quark.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_UNIX_PIPE_END_READ = 0,
    C_UNIX_PIPE_END_WRITE = 1
} CUnixPipeEnd;

C_API CQuark c_unix_error_quark (void);
C_API int    c_unix_open_pipe (int fds[2], int flags);
C_API int    c_unix_set_fd_nonblocking (int fd, bool nonblocking);
C_API int    c_unix_pipe_close (int fds[2], CUnixPipeEnd end);
C_API int    c_unix_fd_query_path (int fd, char** path);

C_END_EXTERN_C

#endif
