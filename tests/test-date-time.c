#include <clib/date-time.h>
#include <clib/memory.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

int main (void)
{
    CDateTime            dateTime;
    CDateTime            beforeParse;
    CDateTime            shifted;
    CDateTime            localDateTime;
    CDateTime            localNow;
    CDate                date;
    CDate                resultDate;
    int64_t              unixUs;
    int64_t              difference;
    uint32_t             hour;
    uint32_t             minute;
    uint32_t             second;
    uint32_t             microsecond;
    uint32_t             month;
    uint32_t             day;
    uint32_t             weekday;
    uint32_t             isoWeek;
    int32_t              year;
    int32_t              isoYear;
    size_t               errorOffset;
    int32_t              offset;
    int32_t              localOffset;
    char*                formatted;
    size_t               formattedSize;
    double               seconds;
    CTimeZoneRules*      rules = c_timezone_rules_new ("America/New_York");
    CTimeZone            localTimezone;
    CDateTimeLocalStatus status;

    assert (c_date_init (&date, 1970, 1, 1));
    assert (c_datetime_init_utc (&dateTime, &date, 0, 0, 0, 0) == 0);
    assert (c_datetime_init_local (&localDateTime, &date, 0, 0, 0, 0) == 0);
    assert (c_datetime_get_offset (&localDateTime, &offset) == 0 && offset >= -86400 && offset <= 86400);
    assert (c_datetime_to_unix_us (&localDateTime, &unixUs) == 0 && unixUs == -(int64_t)offset * 1000000);
    assert (c_datetime_now_local (&localNow) == 0);
    assert (c_datetime_init_today_utc (&localNow) == 0);
    assert (c_datetime_init_today_local (&localNow) == 0);
    errno = 0;
    assert (c_datetime_init_today_utc (NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_init_today_local (NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_now_local (NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_from_unix_us (NULL, 0) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_to_unix_us (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_timezone_init_current (&localTimezone) == 0);
    assert (c_datetime_get_offset (&localNow, &offset) == 0);
    assert (c_timezone_get_offset (&localTimezone, &localOffset) == 0 && offset == localOffset);
    assert (c_datetime_to_unix_us (&dateTime, &unixUs) == 0 && unixUs == 0);
    errno = 0;
    assert (c_datetime_to_unix_seconds (&dateTime, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_to_unix_usec (&dateTime, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_to_unix (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_from_unix_us_offset (&shifted, 0, 3600) == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == 3600);
    assert (c_datetime_from_unix_us (&shifted, 0) == 0);
    assert (c_datetime_add_full (&shifted, 0, 0, 1, 1, 1, 1.5) == 0);
    assert (c_datetime_to_unix_usec (&shifted, &unixUs) == 0 && unixUs == INT64_C (90061500000));
    assert (c_datetime_from_unix_us_local (&shifted, 0) == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset >= -86400 && offset <= 86400);
    assert (c_datetime_from_unix_seconds_local (&shifted, 0) == 0);
    assert (c_datetime_to_unix_us (&shifted, &unixUs) == 0 && unixUs == 0);
    {
        CDateTime before = shifted;
        errno = 0;
        assert (c_datetime_from_unix_us_offset (&shifted, 0, 86401) == -1 && errno == EINVAL &&
                c_datetime_equal (&shifted, &before));
    }
    assert (c_datetime_get_date (&dateTime, &resultDate) == 0 && c_date_compare (&date, &resultDate) == 0);
    errno = 0;
    assert (c_datetime_get_date (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_time (&dateTime, &hour, &minute, &second, &microsecond) == 0);
    assert (hour == 0 && minute == 0 && second == 0 && microsecond == 0);
    assert (c_datetime_get_year (&dateTime, &year) == 0 && year == 1970);
    errno = 0;
    assert (c_datetime_get_year (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_month (&dateTime, &month) == 0 && month == 1);
    errno = 0;
    assert (c_datetime_get_month (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_day (&dateTime, &day) == 0 && day == 1);
    errno = 0;
    assert (c_datetime_get_day (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_day_of_month (&dateTime, &day) == 0 && day == 1);
    errno = 0;
    assert (c_datetime_get_day_of_month (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_ymd (&dateTime, &year, &month, &day) == 0 && year == 1970 && month == 1 && day == 1);
    year = 11;
    month = 22;
    errno = 0;
    assert (c_datetime_get_ymd (&dateTime, &year, &month, NULL) == -1 && errno == EINVAL && year == 11 && month == 22);
    hour = 1;
    minute = 2;
    second = 3;
    microsecond = 4;
    errno = 0;
    assert (c_datetime_get_time (&dateTime, &hour, &minute, &second, NULL) == -1 && errno == EINVAL && hour == 1 &&
            minute == 2 && second == 3 && microsecond == 4);
    assert (c_datetime_get_day_of_week (&dateTime, &weekday) == 0 && weekday == 4);
    errno = 0;
    assert (c_datetime_get_day_of_week (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_hour (&dateTime, &hour) == 0 && hour == 0);
    errno = 0;
    assert (c_datetime_get_hour (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_minute (&dateTime, &minute) == 0 && minute == 0);
    errno = 0;
    assert (c_datetime_get_minute (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_second (&dateTime, &seconds) == 0 && seconds == 0.0);
    errno = 0;
    assert (c_datetime_get_second (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_microsecond (&dateTime, &microsecond) == 0 && microsecond == 0);
    errno = 0;
    assert (c_datetime_get_microsecond (&dateTime, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_get_offset (&dateTime, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_get_utc_offset (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_iso_week (&dateTime, &isoYear, &isoWeek) == 0 && isoYear == 1970 && isoWeek == 1);
    errno = 0;
    assert (c_datetime_get_iso_week (&dateTime, NULL, &isoWeek) == -1 && errno == EINVAL);
    assert (c_datetime_get_week_numbering_year (&dateTime, &isoYear) == 0 && isoYear == 1970);
    errno = 0;
    assert (c_datetime_get_week_numbering_year (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_get_week_of_year (&dateTime, &year) == 0 && year == 1);
    errno = 0;
    assert (c_datetime_get_week_of_year (&dateTime, NULL) == -1 && errno == EINVAL);
    assert (c_datetime_format (&dateTime, c_string_view_from_cstr ("%F %T"), &formatted, &formattedSize) == 0 &&
            strcmp (formatted, "1970-01-01 00:00:00") == 0 && formattedSize == strlen (formatted));
    c_free (formatted);
    assert (c_datetime_init_offset (&shifted, &date, 1, 0, 0, 0, 3600) == 0);
    assert (c_datetime_to_unix_us (&shifted, &unixUs) == 0 && unixUs == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == 3600);
    assert (c_datetime_get_utc_offset (&shifted, &offset) == 0 && offset == 3600);
    assert (c_datetime_convert_offset (&shifted, -18000, &shifted) == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == -18000);
    assert (c_datetime_to_utc (&shifted, &shifted) == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == 0);
    assert (c_datetime_to_local (&shifted, &shifted) == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset >= -86400 && offset <= 86400);
    assert (c_datetime_compare (&dateTime, &shifted) == 0);
    assert (c_datetime_difference (&dateTime, &shifted, &difference) == 0 && difference == 0);
    assert (c_datetime_equal (&dateTime, &shifted));
    assert (c_datetime_hash (&dateTime) == c_datetime_hash (&shifted));
    assert (c_datetime_add_us (&dateTime, 1000001) == 0);
    assert (c_datetime_difference (&shifted, &dateTime, &difference) == 0 && difference == 1000001);
    assert (c_datetime_get_time (&dateTime, &hour, &minute, &second, &microsecond) == 0);
    assert (second == 1 && microsecond == 1);
    assert (c_datetime_add_seconds (&dateTime, 59) == 0);
    assert (c_datetime_add_minutes (&dateTime, 1) == 0);
    assert (c_datetime_add_hours (&dateTime, 1) == 0);
    assert (c_datetime_get_time (&dateTime, &hour, &minute, &second, &microsecond) == 0);
    assert (hour == 1 && minute == 2 && second == 0 && microsecond == 1);
    assert (!c_datetime_equal (&dateTime, &shifted));
    assert (c_date_init (&date, 2000, 1, 31));
    assert (c_datetime_init_offset (&dateTime, &date, 12, 0, 0, 0, 3600) == 0);
    assert (c_datetime_add_months (&dateTime, 1) == 0);
    assert (c_datetime_get_date (&dateTime, &resultDate) == 0);
    assert (resultDate.year == 2000 && resultDate.month == 2 && resultDate.day == 29);
    assert (c_datetime_add_years (&dateTime, 1) == 0);
    assert (c_datetime_get_date (&dateTime, &resultDate) == 0);
    assert (resultDate.year == 2001 && resultDate.month == 2 && resultDate.day == 28);
    assert (c_datetime_add_weeks (&dateTime, 1) == 0);
    assert (c_datetime_get_date (&dateTime, &resultDate) == 0);
    assert (resultDate.year == 2001 && resultDate.month == 3 && resultDate.day == 7);
    assert (c_datetime_add_days (&dateTime, -7) == 0);
    assert (c_datetime_get_date (&dateTime, &resultDate) == 0);
    assert (resultDate.year == 2001 && resultDate.month == 2 && resultDate.day == 28);
    beforeParse = dateTime;
    errno = 0;
    assert (c_datetime_add_hours (&dateTime, INT64_MAX) == -1 && errno == ERANGE);
    assert (c_datetime_equal (&dateTime, &beforeParse));
    errno = 0;
    assert (c_datetime_add_full (NULL, 0, 0, 0, 0, 0, 0.0) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_add_full (&dateTime, INT64_MAX, 0, 0, 0, 0, 0.0) == -1 && errno == ERANGE &&
            c_datetime_equal (&dateTime, &beforeParse));
    errno = 0;
    assert (c_datetime_add_years (&dateTime, INT64_MAX) == -1 && errno == ERANGE);
    assert (c_datetime_equal (&dateTime, &beforeParse));
    errno = 0;
    assert (c_datetime_difference (NULL, &dateTime, &difference) == -1 && errno == EINVAL);
    difference = 17;
    errno = 0;
    assert (c_datetime_difference (NULL, &dateTime, &difference) == -1 && errno == EINVAL && difference == 17);
    assert (c_datetime_from_unix_us (&dateTime, INT64_MAX) == 0);
    beforeParse = dateTime;
    errno = 0;
    assert (c_datetime_add_us (&dateTime, 1) == -1 && errno == ERANGE);
    assert (c_datetime_equal (&dateTime, &beforeParse));
    assert (c_datetime_from_unix_us (&dateTime, INT64_MIN) == 0);
    beforeParse = dateTime;
    errno = 0;
    assert (c_datetime_add_us (&dateTime, -1) == -1 && errno == ERANGE);
    assert (c_datetime_equal (&dateTime, &beforeParse));
    assert (c_datetime_from_unix_us (&shifted, -1) == 0);
    assert (c_datetime_get_date (&shifted, &resultDate) == 0);
    assert (resultDate.year == 1969 && resultDate.month == 12 && resultDate.day == 31);
    assert (c_date_init (&date, 2019, 12, 30));
    assert (c_datetime_init_utc (&dateTime, &date, 0, 0, 0, 0) == 0);
    assert (c_datetime_get_iso_week (&dateTime, &isoYear, &isoWeek) == 0 && isoYear == 2020 && isoWeek == 1);
    assert (rules != NULL);
    assert (c_date_init (&date, 2020, 1, 15));
    assert (c_datetime_init_timezone (&dateTime, rules, &date, 12, 0, 0, 0, &status) == 0 &&
            status == C_DATETIME_LOCAL_NORMAL);
    assert (c_datetime_get_offset (&dateTime, &offset) == 0 && offset == -18000);
    assert (c_datetime_get_iso_week (&dateTime, &isoYear, &isoWeek) == 0 && isoYear == 2020 && isoWeek == 3);
    errno = 0;
    assert (!c_datetime_equal (NULL, &dateTime) && errno == EINVAL);
    errno = 0;
    assert (c_datetime_hash (NULL) == 0 && errno == EINVAL);
    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2020-01-15T12:00:00-05:00"), &dateTime, &errorOffset) ==
            0);
    beforeParse = dateTime;
    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2020-02-30T12:00:00-05:00"), &dateTime, &errorOffset) ==
            -1);
    assert (errorOffset > 0 && c_datetime_compare (&dateTime, &beforeParse) == 0);
    assert (c_date_init (&date, 2020, 3, 8));
    assert (c_datetime_init_timezone (&dateTime, rules, &date, 2, 30, 0, 0, &status) == -1 &&
            status == C_DATETIME_LOCAL_NONEXISTENT);
    assert (c_date_init (&date, 2020, 11, 1));
    assert (c_datetime_init_timezone (&dateTime, rules, &date, 1, 30, 0, 0, &status) == -1 &&
            status == C_DATETIME_LOCAL_AMBIGUOUS);
    assert (c_datetime_init_timezone_full (&dateTime, rules, &date, 1, 30, 0, 0, C_DATETIME_LOCAL_CHOICE_EARLIEST,
                                           &status) == 0 &&
            status == C_DATETIME_LOCAL_AMBIGUOUS);
    assert (c_datetime_to_unix_seconds (&dateTime, &unixUs) == 0 && unixUs == INT64_C (1604208600));
    assert (c_datetime_get_offset (&dateTime, &offset) == 0 && offset == -14400);
    assert (c_datetime_init_timezone_full (&dateTime, rules, &date, 1, 30, 0, 0, C_DATETIME_LOCAL_CHOICE_LATEST,
                                           &status) == 0 &&
            status == C_DATETIME_LOCAL_AMBIGUOUS);
    assert (c_datetime_to_unix_seconds (&dateTime, &unixUs) == 0 && unixUs == INT64_C (1604212200));
    assert (c_datetime_get_offset (&dateTime, &offset) == 0 && offset == -18000);
    errno = 0;
    assert (c_datetime_init_timezone_full (&dateTime, rules, &date, 1, 30, 0, 0, (CDateTimeLocalChoice)99, &status) ==
                -1 &&
            errno == EINVAL);
    assert (c_datetime_from_unix_seconds (&dateTime, -1) == 0);
    assert (c_datetime_to_unix_seconds (&dateTime, &unixUs) == 0 && unixUs == -1);
    assert (c_datetime_to_unix (&dateTime, &unixUs) == 0 && unixUs == -1);
    assert (c_datetime_to_unix_usec (&dateTime, &unixUs) == 0 && unixUs == -1000000);
    assert (c_datetime_from_unix_seconds_offset (&shifted, -1, -18000) == 0);
    assert (c_datetime_to_unix_seconds (&shifted, &unixUs) == 0 && unixUs == -1);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == -18000);
    assert (c_datetime_from_unix_seconds_timezone (&shifted, 1579093200, rules) == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == -18000);
    assert (c_datetime_now_timezone (&localNow, rules) == 0);
    assert (c_datetime_to_unix_seconds (&shifted, &unixUs) == 0 && unixUs == 1579093200);
    assert (c_datetime_from_unix_us_timezone (&shifted, INT64_C (1579093200123456), rules) == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == -18000);
    assert (c_datetime_to_unix_us (&shifted, &unixUs) == 0 && unixUs == INT64_C (1579093200123456));
    {
        CDateTime before = shifted;
        errno = 0;
        assert (c_datetime_from_unix_seconds_offset (&shifted, INT64_MAX, -18000) == -1 && errno == ERANGE &&
                c_datetime_equal (&shifted, &before));
    }
    assert (c_datetime_from_unix_us (&dateTime, -1) == 0);
    assert (c_datetime_to_unix_seconds (&dateTime, &unixUs) == 0 && unixUs == -1);
    c_timezone_rules_free (rules);
    return 0;
}
