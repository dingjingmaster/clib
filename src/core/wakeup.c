#include "wakeup.h"

#include <clib/memory.h>

#include <errno.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

typedef struct
{
#if defined(_WIN32)
    HANDLE event;
#else
    int readFd;
    int writeFd;
#endif
} CWakeupImpl;

int c_wakeup_init (CWakeup* wakeup)
{
    CWakeupImpl* impl;

    if (wakeup == NULL) {
        errno = EINVAL;
        return -1;
    }
    wakeup->impl = NULL;
    impl = (CWakeupImpl*)c_calloc (1, sizeof (*impl));
    if (impl == NULL) {
        return -1;
    }
#if defined(_WIN32)
    impl->event = CreateEventA (NULL, TRUE, FALSE, NULL);
    if (impl->event == NULL) {
        c_free (impl);
        errno = EIO;
        return -1;
    }
#else
    {
        int descriptors[2];
        int flags;

        if (pipe (descriptors) != 0) {
            c_free (impl);
            return -1;
        }
        impl->readFd = descriptors[0];
        impl->writeFd = descriptors[1];
        flags = fcntl (impl->readFd, F_GETFL, 0);
        if (flags < 0 || fcntl (impl->readFd, F_SETFL, flags | O_NONBLOCK) != 0) {
            close (impl->readFd);
            close (impl->writeFd);
            c_free (impl);
            return -1;
        }
        flags = fcntl (impl->writeFd, F_GETFL, 0);
        if (flags < 0 || fcntl (impl->writeFd, F_SETFL, flags | O_NONBLOCK) != 0) {
            close (impl->readFd);
            close (impl->writeFd);
            c_free (impl);
            return -1;
        }
    }
#endif
    wakeup->impl = impl;
    return 0;
}

void c_wakeup_clear (CWakeup* wakeup)
{
    CWakeupImpl* impl;

    if (wakeup == NULL || wakeup->impl == NULL) {
        return;
    }
    impl = (CWakeupImpl*)wakeup->impl;
#if defined(_WIN32)
    CloseHandle (impl->event);
#else
    close (impl->readFd);
    close (impl->writeFd);
#endif
    c_free (impl);
    wakeup->impl = NULL;
}

int c_wakeup_signal (CWakeup* wakeup)
{
    CWakeupImpl* impl;

    if (wakeup == NULL || wakeup->impl == NULL) {
        errno = EINVAL;
        return -1;
    }
    impl = (CWakeupImpl*)wakeup->impl;
#if defined(_WIN32)
    return SetEvent (impl->event) ? 0 : -1;
#else
    {
        const char byte = 1;
        ssize_t    result = write (impl->writeFd, &byte, 1);
        if (result == 1 || (result < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))) {
            return 0;
        }
        return -1;
    }
#endif
}

int c_wakeup_consume (CWakeup* wakeup)
{
    CWakeupImpl* impl;

    if (wakeup == NULL || wakeup->impl == NULL) {
        errno = EINVAL;
        return -1;
    }
    impl = (CWakeupImpl*)wakeup->impl;
#if defined(_WIN32)
    return ResetEvent (impl->event) ? 0 : -1;
#else
    {
        char    buffer[64];
        ssize_t result;
        do {
            result = read (impl->readFd, buffer, sizeof (buffer));
        } while (result > 0);
        if (result < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
            return -1;
        }
        return 0;
    }
#endif
}

intptr_t c_wakeup_handle (const CWakeup* wakeup)
{
    const CWakeupImpl* impl;

    if (wakeup == NULL || wakeup->impl == NULL) {
        return (intptr_t)-1;
    }
    impl = (const CWakeupImpl*)wakeup->impl;
#if defined(_WIN32)
    return (intptr_t)impl->event;
#else
    return (intptr_t)impl->readFd;
#endif
}
