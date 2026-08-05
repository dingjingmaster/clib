#include <clib/memory.h>
#include <clib/unix.h>

#include <assert.h>
#include <errno.h>

#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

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
    return 0;
}
