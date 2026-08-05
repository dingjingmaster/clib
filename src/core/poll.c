#include "poll.h"

#include <errno.h>
#include <limits.h>

#if defined(_WIN32)
#include <winsock2.h>
#else
#include <poll.h>
#endif

int c_poll_wait (CPollFd* fds, size_t count, uint32_t timeoutMs)
{
    size_t index;

    if (count != 0 && fds == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (count > (size_t)ULONG_MAX) {
#else
    if (count > (size_t)(nfds_t)-1) {
#endif
        errno = EOVERFLOW;
        return -1;
    }
#if defined(_WIN32)
    {
        WSAPOLLFD* native = (WSAPOLLFD*)fds;
        int        timeout = timeoutMs > INT_MAX ? INT_MAX : (int)timeoutMs;
        int        result;

        for (index = 0; index < count; ++index) {
            native[index].fd = (SOCKET)fds[index].handle;
            native[index].events = 0;
            native[index].revents = 0;
            if ((fds[index].events & C_POLL_IN) != 0)
                native[index].events |= POLLRDNORM;
            if ((fds[index].events & C_POLL_OUT) != 0)
                native[index].events |= POLLWRNORM;
        }
        result = WSAPoll (native, (ULONG)count, timeout);
        for (index = 0; index < count; ++index) {
            fds[index].revents = 0;
            if ((native[index].revents & (POLLRDNORM | POLLRDBAND)) != 0)
                fds[index].revents |= C_POLL_IN;
            if ((native[index].revents & POLLWRNORM) != 0)
                fds[index].revents |= C_POLL_OUT;
            if ((native[index].revents & POLLERR) != 0)
                fds[index].revents |= C_POLL_ERR;
            if ((native[index].revents & POLLHUP) != 0)
                fds[index].revents |= C_POLL_HUP;
        }
        return result;
    }
#else
    {
        struct pollfd* native = (struct pollfd*)fds;
        int            timeout = timeoutMs > INT_MAX ? INT_MAX : (int)timeoutMs;
        int            result;

        for (index = 0; index < count; ++index) {
            native[index].fd = (int)fds[index].handle;
            native[index].events = 0;
            native[index].revents = 0;
            if ((fds[index].events & C_POLL_IN) != 0)
                native[index].events |= POLLIN;
            if ((fds[index].events & C_POLL_OUT) != 0)
                native[index].events |= POLLOUT;
        }
        result = poll (native, (nfds_t)count, timeout);
        for (index = 0; index < count; ++index) {
            fds[index].revents = 0;
            if ((native[index].revents & POLLIN) != 0)
                fds[index].revents |= C_POLL_IN;
            if ((native[index].revents & POLLOUT) != 0)
                fds[index].revents |= C_POLL_OUT;
            if ((native[index].revents & POLLERR) != 0)
                fds[index].revents |= C_POLL_ERR;
            if ((native[index].revents & POLLHUP) != 0)
                fds[index].revents |= C_POLL_HUP;
        }
        return result;
    }
#endif
}
