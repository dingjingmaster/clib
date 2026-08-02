#include "time-zone.h"

#include "timezone.h"

#include <errno.h>

int c_timezone_init_fixed (CTimeZone* timezone, int32_t offsetSeconds)
{
    if (timezone == NULL || offsetSeconds < -86400 || offsetSeconds > 86400) {
        errno = EINVAL;
        return -1;
    }
    timezone->offsetSeconds = offsetSeconds;
    return 0;
}

int c_timezone_init_utc (CTimeZone* timezone)
{
    return c_timezone_init_fixed (timezone, 0);
}

int c_timezone_init_current (CTimeZone* timezone)
{
    int32_t offsetSeconds;

    if (timezone == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timezone_current_offset (&offsetSeconds) != 0)
        return -1;
    timezone->offsetSeconds = offsetSeconds;
    return 0;
}

int c_timezone_get_offset (const CTimeZone* timezone, int32_t* offsetSeconds)
{
    if (timezone == NULL || offsetSeconds == NULL) {
        errno = EINVAL;
        return -1;
    }
    *offsetSeconds = timezone->offsetSeconds;
    return 0;
}
