#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "unix.h"

#include <clib/memory.h>
#include <clib/poll.h>
#include <clib/quark.h>
#include <clib/source.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#else
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>
#endif

typedef struct
{
    int                  fd;
    short                condition;
    CUnixFDSourceFunc    function;
    void*                userData;
    CSourceDestroyNotify notify;
    uint32_t             sourceId;
    CSourcePollTag       tag;
} CUnixFDSource;

typedef struct
{
    CSourceFunc          function;
    void*                userData;
    CSourceDestroyNotify notify;
    uint32_t             sourceId;
} CUnixSignalSource;

static void c_unix_remove_source_task (void* userData)
{
    uint32_t* sourceId = (uint32_t*)userData;

    if (sourceId != NULL) {
        (void)c_source_destroy_by_id (*sourceId);
        c_free (sourceId);
    }
}

static bool c_unix_queue_source_remove (uint32_t sourceId)
{
    uint32_t* sourceIdCopy;

    sourceIdCopy = c_malloc (sizeof (*sourceIdCopy));
    if (sourceIdCopy == NULL)
        return false;
    *sourceIdCopy = sourceId;
    if (!c_context_invoke (c_context_default (), c_unix_remove_source_task, sourceIdCopy)) {
        c_free (sourceIdCopy);
        return false;
    }
    return true;
}

static bool c_unix_fd_source_dispatch (CSource* source, void* userData)
{
    CUnixFDSource* state = (CUnixFDSource*)userData;
    short          revents = 0;
    bool           repeat = true;

    if (state == NULL || source == NULL) {
        errno = EINVAL;
        return false;
    }
    if (!c_source_query_unix_fd (source, state->tag, &revents))
        return true;
    if (state->function != NULL)
        repeat = state->function (state->fd, revents, state->userData);
    if (!repeat)
        (void)c_unix_queue_source_remove (state->sourceId);
    return repeat;
}

static void c_unix_fd_source_free (void* userData)
{
    CUnixFDSource* state = (CUnixFDSource*)userData;

    if (state == NULL)
        return;
    if (state->notify != NULL)
        state->notify (state->userData);
    c_free (state);
}

static bool c_unix_signal_source_dispatch (void* userData)
{
    CUnixSignalSource* state = (CUnixSignalSource*)userData;
    bool               repeat;

    if (state == NULL || state->function == NULL) {
        errno = EINVAL;
        return false;
    }
    repeat = state->function (state->userData);
    if (!repeat)
        (void)c_unix_queue_source_remove (state->sourceId);
    return repeat;
}

static bool c_unix_signal_source_noop (void* userData)
{
    (void)userData;
    return true;
}

static void c_unix_signal_source_free (void* userData)
{
    CUnixSignalSource* state = (CUnixSignalSource*)userData;

    if (state == NULL)
        return;
    if (state->notify != NULL)
        state->notify (state->userData);
    c_free (state);
}

CQuark c_unix_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-unix-error-quark");
    return quark;
}

CSource* c_unix_fd_source_new (int fd, short condition)
{
    CUnixFDSource* state;
    CSource*       source;

    if (fd < 0 || condition == 0) {
        errno = EINVAL;
        return NULL;
    }
#if defined(_WIN32)
    errno = ENOTSUP;
    return NULL;
#else
    state = c_calloc (1, sizeof (*state));
    if (state == NULL)
        return NULL;
    state->fd = fd;
    state->condition = condition;
    source = c_source_new_extended_full (c_context_default (), NULL, NULL, c_unix_fd_source_dispatch, state,
                                         c_unix_fd_source_free);
    if (source == NULL) {
        c_free (state);
        return NULL;
    }
    state->sourceId = c_source_get_id (source);
    state->tag = c_source_add_unix_fd (source, fd, condition);
    if (state->tag == NULL) {
        (void)c_source_destroy (source);
        return NULL;
    }
    return source;
#endif
}

uint32_t c_unix_fd_add_full (int priority, int fd, short condition, CUnixFDSourceFunc function, void* userData,
                             CSourceDestroyNotify notify)
{
    CSource*       source;
    CUnixFDSource* state;
    uint32_t       sourceId;

    if (fd < 0 || condition == 0 || function == NULL) {
        errno = EINVAL;
        return 0;
    }
#if defined(_WIN32)
    (void)priority;
    (void)userData;
    (void)notify;
    errno = ENOTSUP;
    return 0;
#else
    state = c_calloc (1, sizeof (*state));
    if (state == NULL)
        return 0;
    state->fd = fd;
    state->condition = condition;
    state->function = function;
    state->userData = userData;
    state->notify = notify;
    source = c_source_new_extended_full (c_context_default (), NULL, NULL, c_unix_fd_source_dispatch, state,
                                         c_unix_fd_source_free);
    if (source == NULL) {
        c_free (state);
        return 0;
    }
    state->sourceId = c_source_get_id (source);
    state->tag = c_source_add_unix_fd (source, fd, condition);
    if (state->tag == NULL || !c_source_set_priority (source, priority)) {
        (void)c_source_destroy (source);
        return 0;
    }
    sourceId = state->sourceId;
    c_source_unref (source);
    return sourceId;
#endif
}

uint32_t c_unix_fd_add (int fd, short condition, CUnixFDSourceFunc function, void* userData)
{
    return c_unix_fd_add_full (0, fd, condition, function, userData, NULL);
}

CSource* c_unix_signal_source_new (int signalNumber)
{
    if (signalNumber <= 0) {
        errno = EINVAL;
        return NULL;
    }
    return c_source_new_signal (c_context_default (), signalNumber, c_unix_signal_source_noop, NULL);
}

uint32_t c_unix_signal_add_full (int priority, int signalNumber, CSourceFunc function, void* userData,
                                 CSourceDestroyNotify notify)
{
    CUnixSignalSource* state;
    CSource*           source;

    if (signalNumber <= 0 || function == NULL) {
        errno = EINVAL;
        return 0;
    }
    state = c_calloc (1, sizeof (*state));
    if (state == NULL)
        return 0;
    state->function = function;
    state->userData = userData;
    state->notify = notify;
    source = c_source_new_signal (c_context_default (), signalNumber, c_unix_signal_source_dispatch, state);
    if (source == NULL) {
        c_free (state);
        return 0;
    }
    state->sourceId = c_source_get_id (source);
    if (!c_source_set_callback (source, c_unix_signal_source_dispatch, state, c_unix_signal_source_free)) {
        c_free (state);
        (void)c_source_destroy (source);
        return 0;
    }
    if (!c_source_set_priority (source, priority)) {
        (void)c_source_destroy (source);
        return 0;
    }
    return state->sourceId;
}

uint32_t c_unix_signal_add (int signalNumber, CSourceFunc function, void* userData)
{
    return c_unix_signal_add_full (0, signalNumber, function, userData, NULL);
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
