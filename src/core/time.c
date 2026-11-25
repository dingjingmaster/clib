#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX clock declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "time.h"

#include <errno.h>
#include <time.h>

int c_time_monotonic_us (int64_t* microseconds)
{
    if (microseconds == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    {
        LARGE_INTEGER counter;
        LARGE_INTEGER frequency;

        if (!QueryPerformanceCounter (&counter) || !QueryPerformanceFrequency (&frequency) || frequency.QuadPart <= 0) {
            errno = EIO;
            return -1;
        }
        *microseconds = (int64_t)((counter.QuadPart / frequency.QuadPart) * 1000000 +
                                  (counter.QuadPart % frequency.QuadPart) * 1000000 / frequency.QuadPart);
        return 0;
    }
#else
    {
        struct timespec value;

        if (clock_gettime (CLOCK_MONOTONIC, &value) != 0) {
            return -1;
        }
        *microseconds = (int64_t)value.tv_sec * 1000000 + value.tv_nsec / 1000;
        return 0;
    }
#endif
}

int c_time_real_us (int64_t* microseconds)
{
    if (microseconds == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    {
        FILETIME       value;
        ULARGE_INTEGER ticks;
        const uint64_t unixEpoch = UINT64_C (116444736000000000);

        GetSystemTimeAsFileTime (&value);
        ticks.LowPart = value.dwLowDateTime;
        ticks.HighPart = value.dwHighDateTime;
        if (ticks.QuadPart < unixEpoch) {
            errno = ERANGE;
            return -1;
        }
        *microseconds = (int64_t)((ticks.QuadPart - unixEpoch) / 10);
        return 0;
    }
#else
    {
        struct timespec value;

        if (clock_gettime (CLOCK_REALTIME, &value) != 0) {
            return -1;
        }
        *microseconds = (int64_t)value.tv_sec * 1000000 + value.tv_nsec / 1000;
        return 0;
    }
#endif
}

struct tm* c_localtime_r (const time_t* timer, struct tm* result)
{
    if (timer == NULL || result == NULL) {
        errno = EINVAL;
        return NULL;
    }
#if defined(_WIN32)
    if (localtime_s (result, timer) != 0) {
        errno = EIO;
        return NULL;
    }
    return result;
#else
    return localtime_r (timer, result);
#endif
}
