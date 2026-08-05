#include <clib/memory.h>
#include <clib/context.h>
#include <clib/poll.h>
#include <clib/source.h>
#include <clib/unix.h>

#include <assert.h>
#include <errno.h>
#include <signal.h>

#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

typedef struct
{
    int   count;
    int   fd;
    short condition;
    bool  destroyed;
} UnixSourceState;

static bool record_unix_fd_event (int fd, short condition, void* userData)
{
    UnixSourceState* state = (UnixSourceState*)userData;
    char             buffer[8];

    state->fd = fd;
    state->condition = condition;
    ++state->count;
#if !defined(_WIN32)
    (void)read (fd, buffer, sizeof (buffer));
#else
    (void)buffer;
#endif
    return state->count < 2;
}

static bool record_signal_event (void* userData)
{
    UnixSourceState* state = (UnixSourceState*)userData;

    ++state->count;
    return false;
}

static void mark_destroyed (void* userData)
{
    UnixSourceState* state = (UnixSourceState*)userData;

    state->destroyed = true;
}

int main (void)
{
    int   fds[2] = {-1, -1};
    char* path = NULL;

    assert (c_unix_error_quark () != C_QUARK_INVALID);
    assert (c_unix_open_pipe (fds, 0) == 0);
    assert (fds[0] >= 0 && fds[1] >= 0);
    assert (c_unix_set_fd_nonblocking (fds[0], true) == 0);
    assert (c_unix_fd_query_path (fds[0], &path) == 0);
    assert (path == NULL || path[0] != '\0');
    c_free (path);
#if !defined(_WIN32)
    assert ((fcntl (fds[0], F_GETFL, 0) & O_NONBLOCK) != 0);
    assert (close (fds[0]) == 0);
    assert (close (fds[1]) == 0);
#else
    assert (c_unix_pipe_close (fds, C_UNIX_PIPE_END_READ) == 0);
    assert (c_unix_pipe_close (fds, C_UNIX_PIPE_END_WRITE) == 0);
#endif
    errno = 0;
    assert (c_unix_open_pipe (NULL, 0) == -1 && errno == EINVAL);
#if !defined(_WIN32)
    {
        CSource* source;
        CPollFd  pollFd;

        fds[0] = -1;
        fds[1] = -1;
        assert (c_unix_open_pipe (fds, 0) == 0);
        source = c_unix_fd_source_new (fds[0], C_POLL_IN);
        assert (source != NULL);
        assert (c_source_get_poll_fd (source, &pollFd));
        assert (pollFd.handle == fds[0]);
        assert ((pollFd.events & C_POLL_IN) != 0);
        assert (c_source_destroy (source));
        assert (close (fds[0]) == 0);
        assert (close (fds[1]) == 0);
    }
    {
        UnixSourceState state = {0, -1, 0, false};
        uint32_t        sourceId;

        fds[0] = -1;
        fds[1] = -1;
        assert (c_unix_open_pipe (fds, 0) == 0);
        sourceId = c_unix_fd_add_full (-3, fds[0], C_POLL_IN, record_unix_fd_event, &state, mark_destroyed);
        assert (sourceId != 0);
        assert (write (fds[1], "a", 1) == 1);
        assert (c_context_iteration_timeout (c_context_default (), 100));
        assert (state.count == 1 && state.fd == fds[0] && (state.condition & C_POLL_IN) != 0);
        {
            CSource* found = c_context_find_source_by_id (c_context_default (), sourceId);

            assert (found != NULL);
            c_source_unref (found);
        }
        assert (write (fds[1], "b", 1) == 1);
        assert (c_context_iteration_timeout (c_context_default (), 100));
        assert (state.count == 2);
        assert (c_context_iteration_timeout (c_context_default (), 100));
        assert (state.destroyed);
        errno = 0;
        assert (c_context_find_source_by_id (c_context_default (), sourceId) == NULL && errno == ENOENT);
        assert (close (fds[0]) == 0);
        assert (close (fds[1]) == 0);
    }
    {
        UnixSourceState state = {0, -1, 0, false};
        uint32_t        sourceId;

        sourceId = c_unix_signal_add_full (0, SIGUSR1, record_signal_event, &state, mark_destroyed);
        assert (sourceId != 0);
        assert (raise (SIGUSR1) == 0);
        assert (c_context_iteration_timeout (c_context_default (), 100));
        assert (state.count == 1);
        assert (c_context_iteration_timeout (c_context_default (), 100));
        assert (state.destroyed);
    }
#endif
    errno = 0;
    assert (c_unix_fd_source_new (-1, C_POLL_IN) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_unix_fd_add (-1, C_POLL_IN, record_unix_fd_event, NULL) == 0 && errno == EINVAL);
    errno = 0;
    assert (c_unix_signal_add (0, record_signal_event, NULL) == 0 && errno == EINVAL);
    return 0;
}
