/* NOLINTNEXTLINE(bugprone-reserved-identifier): libc feature-test macro. */
#define _GNU_SOURCE

#include "entropy.h"

#include <errno.h>

#if defined(__APPLE__)
#include <stdlib.h>
#else
#include <fcntl.h>
#if !defined(__ANDROID__)
#include <sys/random.h>
#endif
#include <unistd.h>
#endif

int c_portability_random_bytes (void* buffer, size_t size)
{
#if defined(__APPLE__)
    if (buffer == NULL && size != 0) {
        errno = EINVAL;
        return -1;
    }
    if (size != 0)
        arc4random_buf (buffer, size);
    return 0;
#else
    unsigned char* output = buffer;
    size_t         offset = 0;
    ssize_t        result;
    int            descriptor;

    if (buffer == NULL && size != 0) {
        errno = EINVAL;
        return -1;
    }
#if !defined(__ANDROID__)
    while (offset < size) {
        result = getrandom (output + offset, size - offset, 0);
        if (result > 0) {
            offset += (size_t)result;
            continue;
        }
        if (result < 0 && errno == EINTR)
            continue;
        if (result < 0 && errno != ENOSYS && errno != EPERM)
            return -1;
        break;
    }
#endif
    if (offset == size)
        return 0;
    descriptor = open ("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (descriptor < 0)
        return -1;
    while (offset < size) {
        result = read (descriptor, output + offset, size - offset);
        if (result > 0) {
            offset += (size_t)result;
            continue;
        }
        if (result < 0 && errno == EINTR)
            continue;
        if (result == 0)
            errno = EIO;
        close (descriptor);
        return -1;
    }
    close (descriptor);
    return 0;
#endif
}
