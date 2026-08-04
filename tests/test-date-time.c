#include <clib/date-time.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>

int main (void)
{
    CDateTime            dateTime;
    CDateTime            beforeParse;
    CDateTime            shifted;
    CDate                date;
    CDate                resultDate;
    int64_t              unixUs;
    uint32_t             hour;
    uint32_t             minute;
    uint32_t             second;
    uint32_t             microsecond;
    uint32_t             isoWeek;
    int32_t              isoYear;
    size_t               errorOffset;
    int32_t              offset;
    CTimeZoneRules*      rules = c_timezone_rules_new ("America/New_York");
    CDateTimeLocalStatus status;

    assert (c_date_init (&date, 1970, 1, 1));
    assert (c_datetime_init_utc (&dateTime, &date, 0, 0, 0, 0) == 0);
    assert (c_datetime_to_unix_us (&dateTime, &unixUs) == 0 && unixUs == 0);
    assert (c_datetime_get_date (&dateTime, &resultDate) == 0 && c_date_compare (&date, &resultDate) == 0);
    assert (c_datetime_get_time (&dateTime, &hour, &minute, &second, &microsecond) == 0);
    assert (hour == 0 && minute == 0 && second == 0 && microsecond == 0);
    assert (c_datetime_get_iso_week (&dateTime, &isoYear, &isoWeek) == 0 && isoYear == 1970 && isoWeek == 1);
    assert (c_datetime_init_offset (&shifted, &date, 1, 0, 0, 0, 3600) == 0);
    assert (c_datetime_to_unix_us (&shifted, &unixUs) == 0 && unixUs == 0);
    assert (c_datetime_get_offset (&shifted, &offset) == 0 && offset == 3600);
    assert (c_datetime_compare (&dateTime, &shifted) == 0);
    assert (c_datetime_equal (&dateTime, &shifted));
    assert (c_datetime_hash (&dateTime) == c_datetime_hash (&shifted));
    assert (c_datetime_add_us (&dateTime, 1000001) == 0);
    assert (c_datetime_get_time (&dateTime, &hour, &minute, &second, &microsecond) == 0);
    assert (second == 1 && microsecond == 1);
    assert (!c_datetime_equal (&dateTime, &shifted));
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
    c_timezone_rules_free (rules);
    return 0;
}
