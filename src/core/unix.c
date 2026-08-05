#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "unix.h"

#include <clib/memory.h>
#include <clib/quark.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdio.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#else
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>
#endif

CQuark c_unix_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-unix-error-quark");
    return quark;
}

int c_unix_open_pipe (int fds[2], int flags)
{
    if (fds == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (_pipe (fds, 4096, flags) != 0)
        return -1;
    return 0;
#else
    if (flags != 0 && (flags & ~(O_CLOEXEC | O_NONBLOCK)) != 0) {
        errno = EINVAL;
        return -1;
    }
    if (pipe (fds) != 0)
        return -1;
    if ((flags & O_NONBLOCK) != 0 &&
        (c_unix_set_fd_nonblocking (fds[0], true) != 0 || c_unix_set_fd_nonblocking (fds[1], true) != 0)) {
        int savedErrno = errno;

        (void)close (fds[0]);
        (void)close (fds[1]);
        errno = savedErrno;
        return -1;
    }
#if defined(FD_CLOEXEC)
    if ((flags & O_CLOEXEC) != 0) {
        (void)fcntl (fds[0], F_SETFD, fcntl (fds[0], F_GETFD, 0) | FD_CLOEXEC);
        (void)fcntl (fds[1], F_SETFD, fcntl (fds[1], F_GETFD, 0) | FD_CLOEXEC);
    }
#endif
    return 0;
#endif
}

int c_unix_set_fd_nonblocking (int fd, bool nonblocking)
{
    if (fd < 0) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    (void)nonblocking;
    errno = ENOTSUP;
    return -1;
#else
    {
        int flags = fcntl (fd, F_GETFL, 0);

        if (flags < 0)
            return -1;
        if (nonblocking)
            flags |= O_NONBLOCK;
        else
            flags &= ~O_NONBLOCK;
        return fcntl (fd, F_SETFL, flags);
    }
#endif
}

int c_unix_pipe_close (int fds[2], CUnixPipeEnd end)
{
    int fd;

    if (fds == NULL || (end != C_UNIX_PIPE_END_READ && end != C_UNIX_PIPE_END_WRITE)) {
        errno = EINVAL;
        return -1;
    }
    fd = fds[(int)end];
    if (fd < 0)
        return 0;
    fds[(int)end] = -1;
#if defined(_WIN32)
    return _close (fd);
#else
    return close (fd);
#endif
}

int c_unix_fd_query_path (int fd, char** path)
{
    if (fd < 0 || path == NULL || *path != NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    (void)fd;
    *path = NULL;
    return 0;
#else
    {
        char    linkPath[64];
        char    target[PATH_MAX + 1];
        ssize_t size;

        (void)snprintf (linkPath, sizeof (linkPath), "/proc/self/fd/%d", fd);
        size = readlink (linkPath, target, sizeof (target) - 1);
        if (size < 0) {
            if (errno == ENOENT || errno == ENOTDIR) {
                *path = NULL;
                return 0;
            }
            return -1;
        }
        target[size] = '\0';
        *path = c_strdup (target);
        return *path == NULL ? -1 : 0;
    }
#endif
}
