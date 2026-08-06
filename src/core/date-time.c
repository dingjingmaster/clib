#include "date-time.h"

#include "time.h"

#include "memory.h"

#include <clib/string.h>

#include <errno.h>
#include <limits.h>
#include <stdio.h>

static uint32_t c_datetime_day_of_year (const CDate* date)
{
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    uint32_t             result = date->day;
    uint32_t             month;
    for (month = 1; month < date->month; ++month)
        result += (uint32_t)days[month - 1] +
                  (uint32_t)(month == 2 && date->year % 4 == 0 && (date->year % 100 != 0 || date->year % 400 == 0));
    return result;
}

static uint32_t c_datetime_weekday (const CDate* date)
{
    int32_t              year = date->year;
    uint32_t             month = date->month;
    static const uint8_t offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (month < 3)
        --year;
    return (uint32_t)((year + year / 4 - year / 100 + year / 400 + offsets[month - 1] + date->day) % 7);
}

static uint32_t c_datetime_iso_weekday (const CDate* date)
{
    uint32_t weekday = c_datetime_weekday (date);
    return weekday == 0 ? 7 : weekday;
}

static uint32_t c_datetime_iso_weeks_in_year (int32_t year)
{
    CDate    first;
    uint32_t weekday;

    c_date_init (&first, year, 1, 1);
    weekday = c_datetime_iso_weekday (&first);
    return weekday == 4 || (weekday == 3 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 53 : 52;
}

static void c_datetime_iso_week (const CDate* date, int32_t* year, uint32_t* week)
{
    uint32_t dayOfYear = c_datetime_day_of_year (date);
    uint32_t weekday = c_datetime_iso_weekday (date);
    int32_t  resultYear = date->year;
    int32_t  resultWeek = (int32_t)((dayOfYear - weekday + 10) / 7);

    if (resultWeek < 1) {
        resultYear--;
        resultWeek = (int32_t)c_datetime_iso_weeks_in_year (resultYear);
    } else if (resultWeek > (int32_t)c_datetime_iso_weeks_in_year (resultYear)) {
        resultYear++;
        resultWeek = 1;
    }
    *year = resultYear;
    *week = (uint32_t)resultWeek;
}

static uint32_t c_datetime_week_number (const CDate* date, bool mondayFirst)
{
    CDate    first;
    uint32_t firstWeekday;
    uint32_t firstWeek;
    uint32_t dayOfYear;

    c_date_init (&first, date->year, 1, 1);
    firstWeekday = c_datetime_weekday (&first);
    if (mondayFirst) {
        firstWeek = (1 + 7 - firstWeekday) % 7;
    } else {
        firstWeek = (7 - firstWeekday) % 7;
    }
    dayOfYear = c_datetime_day_of_year (date) - 1;
    return dayOfYear < firstWeek ? 0 : (dayOfYear - firstWeek) / 7 + 1;
}
#include <string.h>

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
    int64_t offsetUs;

    if (dateTime == NULL || date == NULL || hour == NULL || minute == NULL || second == NULL || microsecond == NULL) {
        errno = EINVAL;
        return -1;
    }
    offsetUs = (int64_t)dateTime->utcOffsetSeconds * C_DATETIME_US_PER_SECOND;
    if ((offsetUs > 0 && dateTime->unixUs > INT64_MAX - offsetUs) ||
        (offsetUs < 0 && dateTime->unixUs < INT64_MIN - offsetUs))
        return -1;
    localUs = dateTime->unixUs + offsetUs;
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

int c_datetime_init_local (CDateTime* dateTime, const CDate* date, uint32_t hour, uint32_t minute, uint32_t second,
                           uint32_t microsecond)
{
    CTimeZone localZone;
    int32_t   offsetSeconds;

    if (dateTime == NULL || date == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timezone_init_current (&localZone) != 0 || c_timezone_get_offset (&localZone, &offsetSeconds) != 0)
        return -1;
    return c_datetime_init_offset (dateTime, date, hour, minute, second, microsecond, offsetSeconds);
}

int c_datetime_init_timezone (CDateTime* dateTime, const CTimeZoneRules* rules, const CDate* date, uint32_t hour,
                              uint32_t minute, uint32_t second, uint32_t microsecond, CDateTimeLocalStatus* status)
{
    return c_datetime_init_timezone_full (dateTime, rules, date, hour, minute, second, microsecond,
                                          C_DATETIME_LOCAL_CHOICE_REJECT, status);
}

int c_datetime_init_timezone_full (CDateTime* dateTime, const CTimeZoneRules* rules, const CDate* date, uint32_t hour,
                                   uint32_t minute, uint32_t second, uint32_t microsecond, CDateTimeLocalChoice choice,
                                   CDateTimeLocalStatus* status)
{
    int64_t  localUs;
    int64_t  localSeconds;
    size_t   offsetCount;
    size_t   index;
    size_t   matches = 0;
    int32_t* offsets;
    int32_t  matchedOffset = 0;
    int64_t  matchedUnixUs = 0;
    int32_t  selectedOffset = 0;
    int64_t  selectedUnixUs = 0;

    if (dateTime == NULL || rules == NULL || status == NULL ||
        (choice != C_DATETIME_LOCAL_CHOICE_REJECT && choice != C_DATETIME_LOCAL_CHOICE_EARLIEST &&
         choice != C_DATETIME_LOCAL_CHOICE_LATEST)) {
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
            if (matches == 1 || (choice == C_DATETIME_LOCAL_CHOICE_LATEST ? matchedUnixUs > selectedUnixUs
                                                                          : matchedUnixUs < selectedUnixUs)) {
                selectedUnixUs = matchedUnixUs;
                selectedOffset = actualOffset;
            }
        }
    }
    c_free (offsets);
    if (matches == 1) {
        dateTime->unixUs = matchedUnixUs;
        dateTime->utcOffsetSeconds = matchedOffset;
        return 0;
    }
    *status = matches == 0 ? C_DATETIME_LOCAL_NONEXISTENT : C_DATETIME_LOCAL_AMBIGUOUS;
    if (matches != 0 && choice != C_DATETIME_LOCAL_CHOICE_REJECT) {
        dateTime->unixUs = selectedUnixUs;
        dateTime->utcOffsetSeconds = selectedOffset;
        return 0;
    }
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

int c_datetime_now_local (CDateTime* dateTime)
{
    CDateTime local;
    CTimeZone localZone;
    int64_t   unixUs;
    int32_t   offsetSeconds;

    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_time_real_us (&unixUs) != 0 || c_timezone_init_current (&localZone) != 0 ||
        c_timezone_get_offset (&localZone, &offsetSeconds) != 0)
        return -1;
    local.unixUs = unixUs;
    local.utcOffsetSeconds = offsetSeconds;
    *dateTime = local;
    return 0;
}

int c_datetime_init_today_utc (CDateTime* dateTime)
{
    CDate date;

    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!c_date_init_today_utc (&date))
        return -1;
    return c_datetime_init_utc (dateTime, &date, 0, 0, 0, 0);
}

int c_datetime_init_today_local (CDateTime* dateTime)
{
    CDate     date;
    CTimeZone localZone;
    int32_t   offsetSeconds;

    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!c_date_init_today_local (&date) || c_timezone_init_current (&localZone) != 0 ||
        c_timezone_get_offset (&localZone, &offsetSeconds) != 0)
        return -1;
    return c_datetime_init_offset (dateTime, &date, 0, 0, 0, 0, offsetSeconds);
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

int c_datetime_from_unix_us_offset (CDateTime* dateTime, int64_t unixUs, int32_t utcOffsetSeconds)
{
    CDateTime result;

    if (dateTime == NULL || utcOffsetSeconds < -86400 || utcOffsetSeconds > 86400) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_from_unix_us (&result, unixUs) != 0)
        return -1;
    result.utcOffsetSeconds = utcOffsetSeconds;
    *dateTime = result;
    return 0;
}

int c_datetime_from_unix_us_local (CDateTime* dateTime, int64_t unixUs)
{
    CTimeZone localZone;
    int32_t   offsetSeconds;

    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timezone_init_current (&localZone) != 0 || c_timezone_get_offset (&localZone, &offsetSeconds) != 0)
        return -1;
    return c_datetime_from_unix_us_offset (dateTime, unixUs, offsetSeconds);
}

int c_datetime_now_timezone (CDateTime* dateTime, const CTimeZoneRules* rules)
{
    int64_t unixUs;

    if (dateTime == NULL || rules == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_time_real_us (&unixUs) != 0)
        return -1;
    return c_datetime_from_unix_us_timezone (dateTime, unixUs, rules);
}

int c_datetime_from_unix_seconds (CDateTime* dateTime, int64_t unixSeconds)
{
    if (unixSeconds > INT64_MAX / C_DATETIME_US_PER_SECOND || unixSeconds < INT64_MIN / C_DATETIME_US_PER_SECOND) {
        errno = ERANGE;
        return -1;
    }
    return c_datetime_from_unix_us (dateTime, unixSeconds * C_DATETIME_US_PER_SECOND);
}

int c_datetime_from_unix_seconds_offset (CDateTime* dateTime, int64_t unixSeconds, int32_t utcOffsetSeconds)
{
    CDateTime result;

    if (dateTime == NULL || utcOffsetSeconds < -86400 || utcOffsetSeconds > 86400) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_from_unix_seconds (&result, unixSeconds) != 0)
        return -1;
    result.utcOffsetSeconds = utcOffsetSeconds;
    *dateTime = result;
    return 0;
}

int c_datetime_from_unix_seconds_local (CDateTime* dateTime, int64_t unixSeconds)
{
    CTimeZone localZone;
    int32_t   offsetSeconds;

    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timezone_init_current (&localZone) != 0 || c_timezone_get_offset (&localZone, &offsetSeconds) != 0)
        return -1;
    return c_datetime_from_unix_seconds_offset (dateTime, unixSeconds, offsetSeconds);
}

int c_datetime_from_unix_seconds_timezone (CDateTime* dateTime, int64_t unixSeconds, const CTimeZoneRules* rules)
{
    CDateTime source;
    CDateTime result;

    if (dateTime == NULL || rules == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_from_unix_seconds (&source, unixSeconds) != 0)
        return -1;
    if (c_datetime_convert_timezone (&source, rules, &result) != 0)
        return -1;
    *dateTime = result;
    return 0;
}

int c_datetime_from_unix_us_timezone (CDateTime* dateTime, int64_t unixUs, const CTimeZoneRules* rules)
{
    CDateTime source;
    CDateTime result;

    if (dateTime == NULL || rules == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_from_unix_us (&source, unixUs) != 0)
        return -1;
    if (c_datetime_convert_timezone (&source, rules, &result) != 0)
        return -1;
    *dateTime = result;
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

int c_datetime_to_unix_usec (const CDateTime* dateTime, int64_t* unixUs)
{
    return c_datetime_to_unix_us (dateTime, unixUs);
}

int c_datetime_to_unix_seconds (const CDateTime* dateTime, int64_t* unixSeconds)
{
    int64_t unixUs;

    if (unixSeconds == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_to_unix_us (dateTime, &unixUs) != 0)
        return -1;
    *unixSeconds = unixUs / C_DATETIME_US_PER_SECOND;
    if (unixUs < 0 && unixUs % C_DATETIME_US_PER_SECOND != 0)
        --*unixSeconds;
    return 0;
}

int c_datetime_to_unix (const CDateTime* dateTime, int64_t* unixSeconds)
{
    return c_datetime_to_unix_seconds (dateTime, unixSeconds);
}

int c_datetime_get_date (const CDateTime* dateTime, CDate* date)
{
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;

    return c_datetime_components (dateTime, date, &hour, &minute, &second, &microsecond);
}

int c_datetime_get_ymd (const CDateTime* dateTime, int32_t* year, uint32_t* month, uint32_t* day)
{
    CDate date;

    if (year == NULL || month == NULL || day == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_get_date (dateTime, &date) != 0)
        return -1;
    *year = date.year;
    *month = date.month;
    *day = date.day;
    return 0;
}

int c_datetime_get_year (const CDateTime* dateTime, int32_t* year)
{
    CDate date;
    if (year == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_get_date (dateTime, &date) != 0)
        return -1;
    *year = date.year;
    return 0;
}

int c_datetime_get_month (const CDateTime* dateTime, uint32_t* month)
{
    CDate date;
    if (month == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_get_date (dateTime, &date) != 0)
        return -1;
    *month = date.month;
    return 0;
}

int c_datetime_get_day (const CDateTime* dateTime, uint32_t* day)
{
    CDate date;
    if (day == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_get_date (dateTime, &date) != 0)
        return -1;
    *day = date.day;
    return 0;
}

int c_datetime_get_day_of_month (const CDateTime* dateTime, uint32_t* day)
{
    return c_datetime_get_day (dateTime, day);
}

int c_datetime_get_time (const CDateTime* dateTime, uint32_t* hour, uint32_t* minute, uint32_t* second,
                         uint32_t* microsecond)
{
    CDate date;

    return c_datetime_components (dateTime, &date, hour, minute, second, microsecond);
}

int c_datetime_get_hour (const CDateTime* dateTime, uint32_t* hour)
{
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;

    if (hour == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_datetime_get_time (dateTime, hour, &minute, &second, &microsecond);
}

int c_datetime_get_minute (const CDateTime* dateTime, uint32_t* minute)
{
    uint32_t hour;
    uint32_t second;
    uint32_t microsecond;

    if (minute == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_datetime_get_time (dateTime, &hour, minute, &second, &microsecond);
}

int c_datetime_get_weekday (const CDateTime* dateTime, uint32_t* weekday)
{
    CDate    date;
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;

    if (dateTime == NULL || weekday == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_components (dateTime, &date, &hour, &minute, &second, &microsecond) != 0)
        return -1;
    *weekday = c_datetime_iso_weekday (&date);
    return 0;
}

int c_datetime_get_day_of_week (const CDateTime* dateTime, uint32_t* weekday)
{
    return c_datetime_get_weekday (dateTime, weekday);
}

int c_datetime_get_day_of_year (const CDateTime* dateTime, uint32_t* dayOfYear)
{
    CDate    date;
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;

    if (dateTime == NULL || dayOfYear == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_components (dateTime, &date, &hour, &minute, &second, &microsecond) != 0)
        return -1;
    *dayOfYear = c_datetime_day_of_year (&date);
    return 0;
}

int c_datetime_get_iso_week (const CDateTime* dateTime, int32_t* isoYear, uint32_t* isoWeek)
{
    CDate    date;
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;

    if (dateTime == NULL || isoYear == NULL || isoWeek == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_components (dateTime, &date, &hour, &minute, &second, &microsecond) != 0)
        return -1;
    c_datetime_iso_week (&date, isoYear, isoWeek);
    return 0;
}

int c_datetime_get_week_numbering_year (const CDateTime* dateTime, int32_t* year)
{
    uint32_t week;

    if (year == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_datetime_get_iso_week (dateTime, year, &week);
}

int c_datetime_get_week_of_year (const CDateTime* dateTime, int32_t* week)
{
    int32_t  isoYear;
    uint32_t isoWeek;

    if (week == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_get_iso_week (dateTime, &isoYear, &isoWeek) != 0)
        return -1;
    *week = (int32_t)isoWeek;
    return 0;
}

int c_datetime_get_seconds (const CDateTime* dateTime, double* seconds)
{
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;

    if (dateTime == NULL || seconds == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_get_time (dateTime, &hour, &minute, &second, &microsecond) != 0)
        return -1;
    *seconds = (double)second + (double)microsecond / 1000000.0;
    return 0;
}

int c_datetime_get_second (const CDateTime* dateTime, double* second)
{
    return c_datetime_get_seconds (dateTime, second);
}

int c_datetime_get_microsecond (const CDateTime* dateTime, uint32_t* microsecond)
{
    uint32_t hour;
    uint32_t minute;
    uint32_t second;

    if (microsecond == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_datetime_get_time (dateTime, &hour, &minute, &second, microsecond);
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

int c_datetime_get_utc_offset (const CDateTime* dateTime, int32_t* utcOffsetSeconds)
{
    return c_datetime_get_offset (dateTime, utcOffsetSeconds);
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

static int c_datetime_add_scaled (CDateTime* dateTime, int64_t value, int64_t scale)
{
    if ((value > 0 && value > INT64_MAX / scale) || (value < 0 && value < INT64_MIN / scale)) {
        errno = ERANGE;
        return -1;
    }
    return c_datetime_add_us (dateTime, value * scale);
}

int c_datetime_add_hours (CDateTime* dateTime, int64_t hours)
{
    return c_datetime_add_scaled (dateTime, hours, INT64_C (3600000000));
}

int c_datetime_add_minutes (CDateTime* dateTime, int64_t minutes)
{
    return c_datetime_add_scaled (dateTime, minutes, INT64_C (60000000));
}

int c_datetime_add_seconds (CDateTime* dateTime, int64_t seconds)
{
    return c_datetime_add_scaled (dateTime, seconds, INT64_C (1000000));
}

static int c_datetime_adjust_date (CDateTime* dateTime, int64_t value, int mode)
{
    CDate     date;
    CDateTime result;
    uint32_t  hour;
    uint32_t  minute;
    uint32_t  second;
    uint32_t  microsecond;
    bool      success;

    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_get_date (dateTime, &date) != 0 ||
        c_datetime_get_time (dateTime, &hour, &minute, &second, &microsecond) != 0)
        return -1;
    if (mode == 0)
        success = c_date_add_days (&date, value);
    else if (mode == 1) {
        if ((value > 0 && value > INT64_MAX / 7) || (value < 0 && value < INT64_MIN / 7)) {
            errno = ERANGE;
            return -1;
        }
        success = c_date_add_days (&date, value * 7);
    } else if (mode == 2)
        success = c_date_add_months (&date, value);
    else
        success = c_date_add_years (&date, value);
    if (!success) {
        if (errno == 0)
            errno = ERANGE;
        return -1;
    }
    if (c_datetime_init_offset (&result, &date, hour, minute, second, microsecond, dateTime->utcOffsetSeconds) != 0)
        return -1;
    *dateTime = result;
    return 0;
}

int c_datetime_add_days (CDateTime* dateTime, int64_t days)
{
    return c_datetime_adjust_date (dateTime, days, 0);
}

int c_datetime_add_weeks (CDateTime* dateTime, int64_t weeks)
{
    return c_datetime_adjust_date (dateTime, weeks, 1);
}

int c_datetime_add_months (CDateTime* dateTime, int64_t months)
{
    return c_datetime_adjust_date (dateTime, months, 2);
}

int c_datetime_add_years (CDateTime* dateTime, int64_t years)
{
    return c_datetime_adjust_date (dateTime, years, 3);
}

int c_datetime_add_full (CDateTime* dateTime, int64_t years, int64_t months, int64_t days, int64_t hours,
                         int64_t minutes, double seconds)
{
    CDateTime   result;
    long double microseconds;
    long double fraction;
    int64_t     roundedMicroseconds;

    if (dateTime == NULL) {
        errno = EINVAL;
        return -1;
    }
    microseconds = (long double)seconds * 1000000.0L;
    if (microseconds != microseconds || microseconds > (long double)INT64_MAX ||
        microseconds < (long double)INT64_MIN) {
        errno = ERANGE;
        return -1;
    }
    roundedMicroseconds = (int64_t)microseconds;
    fraction = microseconds - (long double)roundedMicroseconds;
    if (fraction >= 0.5L && roundedMicroseconds != INT64_MAX)
        ++roundedMicroseconds;
    else if (fraction <= -0.5L && roundedMicroseconds != INT64_MIN)
        --roundedMicroseconds;
    result = *dateTime;
    if (c_datetime_add_years (&result, years) != 0 || c_datetime_add_months (&result, months) != 0 ||
        c_datetime_add_days (&result, days) != 0 || c_datetime_add_hours (&result, hours) != 0 ||
        c_datetime_add_minutes (&result, minutes) != 0 || c_datetime_add_us (&result, roundedMicroseconds) != 0)
        return -1;
    *dateTime = result;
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

int c_datetime_difference (const CDateTime* left, const CDateTime* right, int64_t* microseconds)
{
    if (left == NULL || right == NULL || microseconds == NULL) {
        errno = EINVAL;
        return -1;
    }
    if ((right->unixUs >= 0 && left->unixUs < INT64_MIN + right->unixUs) ||
        (right->unixUs < 0 && left->unixUs > INT64_MAX + right->unixUs)) {
        errno = ERANGE;
        return -1;
    }
    *microseconds = right->unixUs - left->unixUs;
    return 0;
}

bool c_datetime_equal (const CDateTime* left, const CDateTime* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return false;
    }
    return left->unixUs == right->unixUs;
}

size_t c_datetime_hash (const CDateTime* dateTime)
{
    uint64_t value;
    uint32_t hash;

    if (dateTime == NULL) {
        errno = EINVAL;
        return 0;
    }
    value = (uint64_t)dateTime->unixUs;
    hash = UINT32_C (2166136261);
    hash ^= (uint32_t)value;
    hash *= UINT32_C (16777619);
    hash ^= (uint32_t)(value >> 32);
    hash *= UINT32_C (16777619);
    return (size_t)hash;
}

static int c_datetime_digit (char value)
{
    return value >= '0' && value <= '9' ? value - '0' : -1;
}

static bool c_datetime_read_digits (CStringView text, size_t* offset, size_t count, uint32_t* value)
{
    size_t   index;
    uint32_t result = 0;
    if (*offset > text.size || count > text.size - *offset)
        return false;
    for (index = 0; index < count; ++index) {
        int digit = c_datetime_digit (text.data[*offset + index]);
        if (digit < 0)
            return false;
        result = result * 10u + (uint32_t)digit;
    }
    *offset += count;
    *value = result;
    return true;
}

int c_datetime_parse_iso8601 (CStringView text, CDateTime* dateTime, size_t* errorOffset)
{
    size_t   offset = 0;
    uint32_t year;
    uint32_t month;
    uint32_t day;
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond = 0;
    int32_t  utcOffset = 0;
    CDate    date;
    char     separator;

    if (errorOffset != NULL)
        *errorOffset = 0;
    if (dateTime == NULL || text.data == NULL || text.size < 20) {
        errno = EINVAL;
        return -1;
    }
    if (!c_datetime_read_digits (text, &offset, 4, &year) || offset >= text.size || text.data[offset++] != '-' ||
        !c_datetime_read_digits (text, &offset, 2, &month) || offset >= text.size || text.data[offset++] != '-' ||
        !c_datetime_read_digits (text, &offset, 2, &day))
        goto parse_error;
    separator = text.data[offset++];
    if (separator != 'T' && separator != ' ')
        goto parse_error;
    if (!c_datetime_read_digits (text, &offset, 2, &hour) || offset >= text.size || text.data[offset++] != ':' ||
        !c_datetime_read_digits (text, &offset, 2, &minute) || offset >= text.size || text.data[offset++] != ':' ||
        !c_datetime_read_digits (text, &offset, 2, &second))
        goto parse_error;
    if (offset < text.size && text.data[offset] == '.') {
        size_t fractionStart;
        size_t fractionCount = 0;
        ++offset;
        fractionStart = offset;
        while (offset < text.size && c_datetime_digit (text.data[offset]) >= 0) {
            ++offset;
            ++fractionCount;
        }
        if (fractionCount == 0 || fractionCount > 6)
            goto parse_error;
        if (!c_datetime_read_digits (text, &fractionStart, fractionCount, &microsecond))
            goto parse_error;
        while (fractionCount++ < 6)
            microsecond *= 10;
    }
    if (offset >= text.size)
        goto parse_error;
    if (text.data[offset] == 'Z') {
        ++offset;
    } else if (text.data[offset] == '+' || text.data[offset] == '-') {
        bool     negative = text.data[offset++] == '-';
        uint32_t offsetHour;
        uint32_t offsetMinute;
        if (!c_datetime_read_digits (text, &offset, 2, &offsetHour) || offset >= text.size ||
            text.data[offset++] != ':' || !c_datetime_read_digits (text, &offset, 2, &offsetMinute) ||
            offsetHour > 23 || offsetMinute > 59)
            goto parse_error;
        utcOffset = (int32_t)(offsetHour * 3600u + offsetMinute * 60u);
        if (negative)
            utcOffset = -utcOffset;
    } else {
        goto parse_error;
    }
    if (offset != text.size || !c_date_init (&date, (int32_t)year, month, day) ||
        c_datetime_init_offset (dateTime, &date, hour, minute, second, microsecond, utcOffset) != 0)
        goto parse_error;
    return 0;

parse_error:
    if (errorOffset != NULL)
        *errorOffset = offset;
    errno = EINVAL;
    return -1;
}

int c_datetime_from_iso8601 (CStringView text, CDateTime* dateTime, size_t* errorOffset)
{
    return c_datetime_parse_iso8601 (text, dateTime, errorOffset);
}

int c_datetime_format_iso8601 (const CDateTime* dateTime, bool includeMicroseconds, char** text, size_t* size)
{
    CDate    date;
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;
    int32_t  offset;
    char     buffer[64];
    int      length;
    if (dateTime == NULL || text == NULL || size == NULL || c_datetime_get_date (dateTime, &date) != 0 ||
        c_datetime_get_time (dateTime, &hour, &minute, &second, &microsecond) != 0 ||
        c_datetime_get_offset (dateTime, &offset) != 0) {
        errno = EINVAL;
        return -1;
    }
    if (offset == 0)
        length = includeMicroseconds ? snprintf (buffer, sizeof (buffer), "%04d-%02u-%02uT%02u:%02u:%02u.%06uZ",
                                                 date.year, date.month, date.day, hour, minute, second, microsecond)
                                     : snprintf (buffer, sizeof (buffer), "%04d-%02u-%02uT%02u:%02u:%02uZ", date.year,
                                                 date.month, date.day, hour, minute, second);
    else {
        int32_t absolute = offset < 0 ? -offset : offset;
        length = includeMicroseconds
                     ? snprintf (buffer, sizeof (buffer), "%04d-%02u-%02uT%02u:%02u:%02u.%06u%c%02d:%02d", date.year,
                                 date.month, date.day, hour, minute, second, microsecond, offset < 0 ? '-' : '+',
                                 absolute / 3600, (absolute % 3600) / 60)
                     : snprintf (buffer, sizeof (buffer), "%04d-%02u-%02uT%02u:%02u:%02u%c%02d:%02d", date.year,
                                 date.month, date.day, hour, minute, second, offset < 0 ? '-' : '+', absolute / 3600,
                                 (absolute % 3600) / 60);
    }
    if (length < 0 || (size_t)length >= sizeof (buffer)) {
        errno = EOVERFLOW;
        return -1;
    }
    *text = (char*)c_malloc ((size_t)length + 1);
    if (*text == NULL)
        return -1;
    memcpy (*text, buffer, (size_t)length + 1);
    *size = (size_t)length;
    return 0;
}

int c_datetime_format_pattern (const CDateTime* dateTime, CStringView pattern, char** text, size_t* size)
{
    CDate    date;
    uint32_t hour;
    uint32_t minute;
    uint32_t second;
    uint32_t microsecond;
    CString* output;
    size_t   index;
    char     part[64];
    int      length;
    int32_t  isoYear;
    uint32_t isoWeek;

    if (dateTime == NULL || (pattern.data == NULL && pattern.size != 0) || text == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_datetime_components (dateTime, &date, &hour, &minute, &second, &microsecond) != 0) {
        errno = ERANGE;
        return -1;
    }
    output = c_string_new (NULL);
    if (output == NULL)
        return -1;
    for (index = 0; index < pattern.size; ++index) {
        if (pattern.data[index] != '%') {
            if (c_string_append_char (output, pattern.data[index]) != 0)
                goto error;
            continue;
        }
        if (++index == pattern.size) {
            errno = EINVAL;
            goto error;
        }
        switch (pattern.data[index]) {
        case '%':
            length = snprintf (part, sizeof (part), "%%");
            break;
        case 'n':
            length = snprintf (part, sizeof (part), "\n");
            break;
        case 't':
            length = snprintf (part, sizeof (part), "\t");
            break;
        case 'F':
            length = snprintf (part, sizeof (part), "%04d-%02u-%02u", date.year, date.month, date.day);
            break;
        case 'c': {
            static const char* names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
            static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                           "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
            length = snprintf (part, sizeof (part), "%s %s %2u %02u:%02u:%02u %04d", names[c_datetime_weekday (&date)],
                               months[date.month - 1], date.day, hour, minute, second, date.year);
            break;
        }
        case 'x':
            length = snprintf (part, sizeof (part), "%02u/%02u/%02d", date.month, date.day, date.year % 100);
            break;
        case 'X':
            length = snprintf (part, sizeof (part), "%02u:%02u:%02u", hour, minute, second);
            break;
        case 'v': {
            static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                           "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
            length = snprintf (part, sizeof (part), "%2u-%s-%04d", date.day, months[date.month - 1], date.year);
            break;
        }
        case 'D':
            length = snprintf (part, sizeof (part), "%02u/%02u/%02d", date.month, date.day, date.year % 100);
            break;
        case 'C':
            length = snprintf (part, sizeof (part), "%02d", date.year / 100);
            break;
        case 'y':
            length = snprintf (part, sizeof (part), "%02d", date.year % 100);
            break;
        case 'Y':
            length = snprintf (part, sizeof (part), "%04d", date.year);
            break;
        case 'm':
            length = snprintf (part, sizeof (part), "%02u", date.month);
            break;
        case 'd':
            length = snprintf (part, sizeof (part), "%02u", date.day);
            break;
        case 'e':
            length = snprintf (part, sizeof (part), "%2u", date.day);
            break;
        case 'j':
            length = snprintf (part, sizeof (part), "%03u", c_datetime_day_of_year (&date));
            break;
        case 'u':
            length = snprintf (part, sizeof (part), "%u", c_datetime_iso_weekday (&date));
            break;
        case 'w':
            length = snprintf (part, sizeof (part), "%u", c_datetime_weekday (&date));
            break;
        case 'U':
            length = snprintf (part, sizeof (part), "%02u", c_datetime_week_number (&date, false));
            break;
        case 'W':
            length = snprintf (part, sizeof (part), "%02u", c_datetime_week_number (&date, true));
            break;
        case 'V':
            c_datetime_iso_week (&date, &isoYear, &isoWeek);
            length = snprintf (part, sizeof (part), "%02u", isoWeek);
            break;
        case 'G':
            c_datetime_iso_week (&date, &isoYear, &isoWeek);
            length = snprintf (part, sizeof (part), "%04d", isoYear);
            break;
        case 'g':
            c_datetime_iso_week (&date, &isoYear, &isoWeek);
            length = snprintf (part, sizeof (part), "%02d", isoYear % 100);
            break;
        case 'a': {
            static const char* names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
            length = snprintf (part, sizeof (part), "%s", names[c_datetime_weekday (&date)]);
            break;
        }
        case 'A': {
            static const char* names[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
            length = snprintf (part, sizeof (part), "%s", names[c_datetime_weekday (&date)]);
            break;
        }
        case 'b':
        case 'h': {
            static const char* names[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                          "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
            length = snprintf (part, sizeof (part), "%s", names[date.month - 1]);
            break;
        }
        case 'B': {
            static const char* names[] = {"January", "February", "March",     "April",   "May",      "June",
                                          "July",    "August",   "September", "October", "November", "December"};
            length = snprintf (part, sizeof (part), "%s", names[date.month - 1]);
            break;
        }
        case 'H':
            length = snprintf (part, sizeof (part), "%02u", hour);
            break;
        case 'k':
            length = snprintf (part, sizeof (part), "%2u", hour);
            break;
        case 'I':
            length = snprintf (part, sizeof (part), "%02u", hour % 12 == 0 ? 12 : hour % 12);
            break;
        case 'l':
            length = snprintf (part, sizeof (part), "%2u", hour % 12 == 0 ? 12 : hour % 12);
            break;
        case 'M':
            length = snprintf (part, sizeof (part), "%02u", minute);
            break;
        case 'R':
            length = snprintf (part, sizeof (part), "%02u:%02u", hour, minute);
            break;
        case 'S':
            length = snprintf (part, sizeof (part), "%02u", second);
            break;
        case 'T':
            length = snprintf (part, sizeof (part), "%02u:%02u:%02u", hour, minute, second);
            break;
        case 'r':
            length = snprintf (part, sizeof (part), "%02u:%02u:%02u %s", hour % 12 == 0 ? 12 : hour % 12, minute,
                               second, hour < 12 ? "AM" : "PM");
            break;
        case 'f':
            length = snprintf (part, sizeof (part), "%06u", microsecond);
            break;
        case 'p':
            length = snprintf (part, sizeof (part), "%s", hour < 12 ? "AM" : "PM");
            break;
        case 's': {
            int64_t seconds = dateTime->unixUs / 1000000;
            if (dateTime->unixUs < 0 && dateTime->unixUs % 1000000 != 0)
                --seconds;
            length = snprintf (part, sizeof (part), "%lld", (long long)seconds);
            break;
        }
        case 'z': {
            int32_t  offset = dateTime->utcOffsetSeconds;
            char     sign = offset < 0 ? '-' : '+';
            uint32_t absolute = (uint32_t)(offset < 0 ? -((int64_t)offset) : offset);
            length = snprintf (part, sizeof (part), "%c%02u%02u", sign, absolute / 3600, (absolute % 3600) / 60);
            break;
        }
        case 'Z': {
            int32_t  offset = dateTime->utcOffsetSeconds;
            char     sign = offset < 0 ? '-' : '+';
            uint32_t absolute = (uint32_t)(offset < 0 ? -((int64_t)offset) : offset);
            length = offset == 0 ? snprintf (part, sizeof (part), "UTC")
                                 : snprintf (part, sizeof (part), "UTC%c%02u:%02u", sign, absolute / 3600,
                                             (absolute % 3600) / 60);
            break;
        }
        default:
            errno = EINVAL;
            goto error;
        }
        if (length < 0 || (size_t)length >= sizeof (part) || c_string_append_length (output, part, (size_t)length) != 0)
            goto error;
    }
    return c_string_free_to_data (output, text, size);

error:
    c_string_free (output);
    return -1;
}

int c_datetime_format (const CDateTime* dateTime, CStringView pattern, char** text, size_t* size)
{
    return c_datetime_format_pattern (dateTime, pattern, text, size);
}

int c_datetime_convert_offset (const CDateTime* source, int32_t utcOffsetSeconds, CDateTime* result)
{
    if (source == NULL || result == NULL || utcOffsetSeconds < -86400 || utcOffsetSeconds > 86400) {
        errno = EINVAL;
        return -1;
    }
    result->unixUs = source->unixUs;
    result->utcOffsetSeconds = utcOffsetSeconds;
    return 0;
}

int c_datetime_to_utc (const CDateTime* source, CDateTime* result)
{
    return c_datetime_convert_offset (source, 0, result);
}

int c_datetime_to_local (const CDateTime* source, CDateTime* result)
{
    CTimeZone localZone;
    int32_t   offsetSeconds;

    if (source == NULL || result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timezone_init_current (&localZone) != 0 || c_timezone_get_offset (&localZone, &offsetSeconds) != 0)
        return -1;
    return c_datetime_convert_offset (source, offsetSeconds, result);
}

int c_datetime_convert_timezone (const CDateTime* source, const CTimeZoneRules* rules, CDateTime* result)
{
    int32_t offset;
    bool    isDst;
    if (source == NULL || rules == NULL || result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_timezone_rules_get_offset (rules, source->unixUs / C_DATETIME_US_PER_SECOND, &offset, &isDst) != 0)
        return -1;
    (void)isDst;
    result->unixUs = source->unixUs;
    result->utcOffsetSeconds = offset;
    return 0;
}

int c_datetime_to_timezone (const CDateTime* source, const CTimeZoneRules* rules, CDateTime* result)
{
    return c_datetime_convert_timezone (source, rules, result);
}

int c_datetime_get_timezone_abbreviation (const CDateTime* dateTime, const CTimeZoneRules* rules,
                                          const char** abbreviation)
{
    int64_t unixSeconds;

    if (dateTime == NULL || rules == NULL || abbreviation == NULL) {
        errno = EINVAL;
        return -1;
    }
    unixSeconds = dateTime->unixUs / C_DATETIME_US_PER_SECOND;
    if (dateTime->unixUs < 0 && dateTime->unixUs % C_DATETIME_US_PER_SECOND != 0)
        --unixSeconds;
    return c_timezone_rules_get_abbreviation (rules, unixSeconds, abbreviation);
}

int c_datetime_is_daylight_savings (const CDateTime* dateTime, const CTimeZoneRules* rules, bool* isDst)
{
    int64_t unixSeconds;
    int32_t offset;

    if (dateTime == NULL || rules == NULL || isDst == NULL) {
        errno = EINVAL;
        return -1;
    }
    unixSeconds = dateTime->unixUs / C_DATETIME_US_PER_SECOND;
    if (dateTime->unixUs < 0 && dateTime->unixUs % C_DATETIME_US_PER_SECOND != 0)
        --unixSeconds;
    return c_timezone_rules_get_offset (rules, unixSeconds, &offset, isDst);
}
