#include <clib/poll.h>
#include <clib/wakeup.h>

#include <errno.h>

int main (void)
{
    CPollFd fds[1];
    CWakeup wakeup;

    if (c_poll_wait (NULL, 0, 0) != 0) {
        return 1;
    }
    errno = 0;
    if (c_poll_wait (NULL, 1, 0) != -1 || errno != EINVAL) {
        return 2;
    }
    if (c_wakeup_init (&wakeup) != 0 || c_wakeup_signal (&wakeup) != 0) {
        c_wakeup_clear (&wakeup);
        return 3;
    }
#if defined(_WIN32)
    c_wakeup_clear (&wakeup);
    return 0;
#else
    fds[0].handle = c_wakeup_handle (&wakeup);
    fds[0].events = C_POLL_IN;
    fds[0].revents = 0;
    if (c_poll_wait (fds, 1, 1000) != 1 || (fds[0].revents & C_POLL_IN) == 0 || c_wakeup_consume (&wakeup) != 0) {
        c_wakeup_clear (&wakeup);
        return 4;
    }
    c_wakeup_clear (&wakeup);
    return 0;
#endif
}
