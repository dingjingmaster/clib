#include "date-time.h"

#include "time.h"

#include "memory.h"

#include <errno.h>
#include <limits.h>

#define C_DATETIME_US_PER_SECOND INT64_C (1000000)
#define C_DATETIME_US_PER_DAY INT64_C (86400000000)

static bool c_datetime_valid_time (uint32_t hour, uint32_t minute, uint32_t second, uint32_t microsecond)
{
    return hour < 24 && minute < 60 && second < 60 && microsecond < 1000000;
}

static int c_datetime_local_us (const CDate* date, uint32_t hour, uint32_t minute, uint32_t second,
                                uint32_t microsecond, int64_t* value)
{
    CDate   epoch;
    int64_t days;

    if (!c_date_is_valid (date) || !c_datetime_valid_time (hour, minute, second, microsecond) || value == NULL)
        return -1;
    c_date_init (&epoch, 1970, 1, 1);
    if (c_date_days_between (&epoch, date, &days) != 0 || days > INT64_MAX / C_DATETIME_US_PER_DAY ||
        days < INT64_MIN / C_DATETIME_US_PER_DAY)
        return -1;
    *value = days * C_DATETIME_US_PER_DAY + (int64_t)hour * 3600 * C_DATETIME_US_PER_SECOND +
             (int64_t)minute * 60 * C_DATETIME_US_PER_SECOND + (int64_t)second * C_DATETIME_US_PER_SECOND + microsecond;
    return 0;
}

static int c_datetime_components (const CDateTime* dateTime, CDate* date, uint32_t* hour, uint32_t* minute,
                                  uint32_t* second, uint32_t* microsecond)
{
    CDate   epoch;
    int64_t localUs;
    int64_t days;
    int64_t remainder;

    if (dateTime == NULL || date == NULL || hour == NULL || minute == NULL || second == NULL || microsecond == NULL)
        return -1;
    if ((dateTime->utcOffsetSeconds > 0 &&
         dateTime->utcOffsetSeconds > (INT64_MAX - dateTime->unixUs) / C_DATETIME_US_PER_SECOND) ||
        (dateTime->utcOffsetSeconds < 0 &&
         dateTime->utcOffsetSeconds < (INT64_MIN - dateTime->unixUs) / C_DATETIME_US_PER_SECOND))
        return -1;
    localUs = dateTime->unixUs + (int64_t)dateTime->utcOffsetSeconds * C_DATETIME_US_PER_SECOND;
    days = localUs / C_DATETIME_US_PER_DAY;
    remainder = localUs % C_DATETIME_US_PER_DAY;
    if (remainder < 0) {
        --days;
        remainder += C_DATETIME_US_PER_DAY;
    }
    c_date_init (&epoch, 1970, 1, 1);
    if (!c_date_add_days (&epoch, days))
        return -1;
    *date = epoch;
    *hour = (uint32_t)(remainder / (3600 * C_DATETIME_US_PER_SECOND));
    remainder %= 3600 * C_DATETIME_US_PER_SECOND;
    *minute = (uint32_t)(remainder / (60 * C_DATETIME_US_PER_SECOND));
    remainder %= 60 * C_DATETIME_US_PER_SECOND;
    *second = (uint32_t)(remainder / C_DATETIME_US_PER_SECOND);
    *microsecond = (uint32_t)(remainder % C_DATETIME_US_PER_SECOND);
    return 0;
}

int c_datetime_init_offset (CDateTime* dateTime, const CDate* date, uint32_t hour, uint32_t minute, uint32_t second,
                            uint32_t microsecond, int32_t utcOffsetSeconds)
{
    int64_t localUs;
    int64_t offsetUs;

    if (dateTime == NULL || utcOffsetSeconds < -86400 || utcOffsetSeconds > 86400) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_local_us (date, hour, minute, second, microsecond, &localUs) != 0) {
        errno = EINVAL;
        return -1;
    }
    offsetUs = (int64_t)utcOffsetSeconds * C_DATETIME_US_PER_SECOND;
    if ((offsetUs > 0 && localUs < INT64_MIN + offsetUs) || (offsetUs < 0 && localUs > INT64_MAX + offsetUs)) {
        errno = ERANGE;
        return -1;
    }
    dateTime->unixUs = localUs - offsetUs;
    dateTime->utcOffsetSeconds = utcOffsetSeconds;
    return 0;
}

int c_datetime_init_utc (CDateTime* dateTime, const CDate* date, uint32_t hour, uint32_t minute, uint32_t second,
                         uint32_t microsecond)
{
    return c_datetime_init_offset (dateTime, date, hour, minute, second, microsecond, 0);
}

int c_datetime_init_timezone (CDateTime* dateTime, const CTimeZoneRules* rules, const CDate* date, uint32_t hour,
                              uint32_t minute, uint32_t second, uint32_t microsecond, CDateTimeLocalStatus* status)
{
    int64_t  localUs;
    int64_t  localSeconds;
    size_t   offsetCount;
    size_t   index;
    size_t   matches = 0;
    int32_t* offsets;
    int32_t  matchedOffset = 0;
    int64_t  matchedUnixUs = 0;

    if (dateTime == NULL || rules == NULL || status == NULL) {
        errno = EINVAL;
        return -1;
    }
    *status = C_DATETIME_LOCAL_NORMAL;
    if (c_datetime_local_us (date, hour, minute, second, microsecond, &localUs) != 0) {
        errno = EINVAL;
        return -1;
    }
    if (localUs / C_DATETIME_US_PER_SECOND < INT64_MIN || localUs / C_DATETIME_US_PER_SECOND > INT64_MAX) {
        errno = ERANGE;
        return -1;
    }
    if (c_timezone_rules_get_offsets (rules, NULL, 0, &offsetCount) == 0 || errno != ERANGE) {
        errno = EINVAL;
        return -1;
    }
    offsets = c_malloc (offsetCount * sizeof (*offsets));
    if (offsets == NULL || c_timezone_rules_get_offsets (rules, offsets, offsetCount, &offsetCount) != 0) {
        c_free (offsets);
        return -1;
    }
    localSeconds = localUs / C_DATETIME_US_PER_SECOND;
    for (index = 0; index != offsetCount; ++index) {
        int32_t actualOffset;
        bool    isDst;
        int64_t candidate = localSeconds - offsets[index];
        if (c_timezone_rules_get_offset (rules, candidate, &actualOffset, &isDst) == 0 &&
            actualOffset == offsets[index]) {
            ++matches;
            matchedOffset = actualOffset;
            matchedUnixUs = localUs - (int64_t)actualOffset * C_DATETIME_US_PER_SECOND;
        }
    }
    c_free (offsets);
    if (matches == 1) {
        dateTime->unixUs = matchedUnixUs;
        dateTime->utcOffsetSeconds = matchedOffset;
        return 0;
    }
    *status = matches == 0 ? C_DATETIME_LOCAL_NONEXISTENT : C_DATETIME_LOCAL_AMBIGUOUS;
    errno = EINVAL;
    return -1;
}

int c_datetime_now_utc (CDateTime* dateTime)
{
    int64_t unixUs;

    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_time_real_us (&unixUs) != 0)
        return -1;
    return c_datetime_from_unix_us (dateTime, unixUs);
}

int c_datetime_from_unix_us (CDateTime* dateTime, int64_t unixUs)
{
    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    dateTime->unixUs = unixUs;
    dateTime->utcOffsetSeconds = 0;
    return 0;
}

int c_datetime_to_unix_us (const CDateTime* dateTime, int64_t* unixUs)
{
    if (dateTime == NULL || unixUs == NULL) {
        errno = EINVAL;
        return -1;
    }
    *unixUs = dateTime->unixUs;
    return 0;
}

int c_datetime_get_date (const CDateTime* dateTime, CDate* date)
{
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;

    return c_datetime_components (dateTime, date, &hour, &minute, &second, &microsecond);
}

int c_datetime_get_time (const CDateTime* dateTime, uint32_t* hour, uint32_t* minute, uint32_t* second,
                         uint32_t* microsecond)
{
    CDate date;

    return c_datetime_components (dateTime, &date, hour, minute, second, microsecond);
}

int c_datetime_get_offset (const CDateTime* dateTime, int32_t* utcOffsetSeconds)
{
    if (dateTime == NULL || utcOffsetSeconds == NULL) {
        errno = EINVAL;
        return -1;
    }
    *utcOffsetSeconds = dateTime->utcOffsetSeconds;
    return 0;
}

int c_datetime_add_us (CDateTime* dateTime, int64_t microseconds)
{
    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    if ((microseconds > 0 && dateTime->unixUs > INT64_MAX - microseconds) ||
        (microseconds < 0 && dateTime->unixUs < INT64_MIN - microseconds)) {
        errno = ERANGE;
        return -1;
    }
    dateTime->unixUs += microseconds;
    return 0;
}

int c_datetime_compare (const CDateTime* left, const CDateTime* right)
{
    if (left == NULL || right == NULL)
        return 0;
    if (left->unixUs < right->unixUs)
        return -1;
    if (left->unixUs > right->unixUs)
        return 1;
    return 0;
}
