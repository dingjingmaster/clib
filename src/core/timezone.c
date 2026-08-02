#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX time declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "timezone.h"

#include <errno.h>
#include <time.h>

int c_timezone_current_offset (int32_t* offsetSeconds)
{
    time_t    now;
    struct tm localValue;
    struct tm universalValue;
    time_t    localAsLocal;
    time_t    universalAsLocal;
    double    difference;

    if (offsetSeconds == NULL) {
        errno = EINVAL;
        return -1;
    }
    now = time (NULL);
    if (now == (time_t)-1) {
        return -1;
    }
#if defined(_WIN32)
    if (localtime_s (&localValue, &now) != 0 || gmtime_s (&universalValue, &now) != 0) {
        errno = EIO;
        return -1;
    }
#else
    if (localtime_r (&now, &localValue) == NULL || gmtime_r (&now, &universalValue) == NULL) {
        errno = EIO;
        return -1;
    }
#endif
    localValue.tm_isdst = -1;
    universalValue.tm_isdst = -1;
    localAsLocal = mktime (&localValue);
    universalAsLocal = mktime (&universalValue);
    if (localAsLocal == (time_t)-1 || universalAsLocal == (time_t)-1) {
        errno = EIO;
        return -1;
    }
    difference = difftime (localAsLocal, universalAsLocal);
    if (difference < INT32_MIN || difference > INT32_MAX) {
        errno = ERANGE;
        return -1;
    }
    *offsetSeconds = (int32_t)difference;
    return 0;
}
