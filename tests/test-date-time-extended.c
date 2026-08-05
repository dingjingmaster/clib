#include <clib/date-time.h>
#include <clib/memory.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

int main (void)
{
    CDateTime       value;
    CDateTime       converted;
    CDateTime       conversionSentinel = {123, 456};
    CTimeZoneRules* rules;
    char*           text = NULL;
    const char*     abbreviation = NULL;
    size_t          size = 0;
    size_t          errorOffset = 0;
    uint32_t        weekday;
    uint32_t        dayOfYear;
    double          seconds;
    bool            isDst;
    CDateTime       sentinel = {123, 456};
    char            sentinelText[] = "keep";
    const char*     abbreviationSentinel = "keep";

    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2024-02-29T12:34:56.123456+08:00"), &value,
                                      &errorOffset) == 0);
    assert (c_datetime_from_iso8601 (c_string_view_from_cstr ("2024-02-29T12:34:56.123456+08:00"), &value,
                                     &errorOffset) == 0);
    assert (c_datetime_format_iso8601 (&value, true, &text, &size) == 0);
    assert (size == strlen ("2024-02-29T12:34:56.123456+08:00") &&
            strcmp (text, "2024-02-29T12:34:56.123456+08:00") == 0);
    c_free (text);
    assert (c_datetime_format_pattern (&value, c_string_view_from_cstr ("%Z"), &text, &size) == 0 &&
            strcmp (text, "UTC+08:00") == 0);
    c_free (text);
    assert (c_datetime_format_pattern (&value, c_string_view_from_cstr ("%Y/%m/%d %H:%M:%S.%f %z"), &text, &size) ==
                0 &&
            strcmp (text, "2024/02/29 12:34:56.123456 +0800") == 0);
    c_free (text);
    assert (c_datetime_format_pattern (&value, c_string_view_from_cstr ("%A %B %j %I:%M %p %s"), &text, &size) == 0 &&
            strcmp (text, "Thursday February 060 12:34 PM 1709181296") == 0);
    c_free (text);
    assert (c_datetime_format_pattern (&value, c_string_view_from_cstr ("%F %D %R %T %r%n%t"), &text, &size) == 0 &&
            strcmp (text, "2024-02-29 02/29/24 12:34 12:34:56 12:34:56 PM\n\t") == 0);
    c_free (text);
    assert (c_datetime_format_pattern (&value, c_string_view_from_cstr ("%C %y %u %w %U %W %V %G %g"), &text, &size) ==
                0 &&
            strcmp (text, "20 24 4 4 08 09 09 2024 24") == 0);
    c_free (text);
    assert (c_datetime_format_pattern (&value, c_string_view_from_cstr ("%c|%x|%X|%v"), &text, &size) == 0 &&
            strcmp (text, "Thu Feb 29 12:34:56 2024|02/29/24|12:34:56|29-Feb-2024") == 0);
    c_free (text);
    assert (c_datetime_get_weekday (&value, &weekday) == 0 && weekday == 4);
    assert (c_datetime_get_day_of_year (&value, &dayOfYear) == 0 && dayOfYear == 60);
    assert (c_datetime_get_seconds (&value, &seconds) == 0 && seconds == 56.123456);
    errno = 0;
    assert (c_datetime_convert_offset (&value, 86401, &conversionSentinel) == -1 && errno == EINVAL &&
            conversionSentinel.unixUs == 123 && conversionSentinel.utcOffsetSeconds == 456);
    errno = 0;
    assert (c_datetime_from_unix_seconds_offset (&conversionSentinel, INT64_MAX, 3600) == -1 && errno == ERANGE &&
            conversionSentinel.unixUs == 123 && conversionSentinel.utcOffsetSeconds == 456);
    text = sentinelText;
    size = 4;
    errno = 0;
    assert (c_datetime_format_iso8601 (NULL, false, &text, &size) == -1 && errno == EINVAL);
    assert (text == sentinelText && size == 4);
    errno = 0;
    assert (c_datetime_format_pattern (&value, c_string_view_from_cstr ("%Q"), &text, &size) == -1 && errno == EINVAL);
    assert (text == sentinelText && size == 4);
    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2024-02-30T12:00:00Z"), &sentinel, &errorOffset) == -1);
    assert (errno == EINVAL && errorOffset > 0 && sentinel.unixUs == 123 && sentinel.utcOffsetSeconds == 456);

    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("1969-12-31T23:59:59.1-05:30"), &value, &errorOffset) ==
            0);
    assert (c_datetime_format_iso8601 (&value, false, &text, &size) == 0);
    assert (strcmp (text, "1969-12-31T23:59:59-05:30") == 0 && size == strlen (text));
    c_free (text);
    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2024-01-01T00:00:00+23:59"), &value, &errorOffset) ==
            0);
    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2024-01-01T00:00:00-23:59"), &value, &errorOffset) ==
            0);
    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2024-01-01T00:00:00+24:00"), &sentinel, &errorOffset) ==
            -1);
    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2024-01-01T00:00:00.1234567Z"), &sentinel,
                                      &errorOffset) == -1);
    assert (errno == EINVAL && sentinel.unixUs == 123 && sentinel.utcOffsetSeconds == 456);

    assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2024-01-01T00:00:00Z"), &value, &errorOffset) == 0);
    rules = c_timezone_rules_new ("UTC");
    assert (rules != NULL && c_datetime_convert_timezone (&value, rules, &converted) == 0);
    errno = 0;
    assert (c_datetime_convert_timezone (&value, rules, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_datetime_to_timezone (&value, rules, NULL) == -1 && errno == EINVAL);
    abbreviation = abbreviationSentinel;
    errno = 0;
    assert (c_datetime_get_timezone_abbreviation (&value, rules, NULL) == -1 && errno == EINVAL &&
            abbreviation == abbreviationSentinel);
    isDst = true;
    errno = 0;
    assert (c_datetime_is_daylight_savings (&value, rules, NULL) == -1 && errno == EINVAL && isDst);
    c_timezone_rules_free (rules);

    {
        rules = c_timezone_rules_new ("America/New_York");
        assert (rules != NULL);
        assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2020-01-15T12:00:00Z"), &value, &errorOffset) == 0);
        assert (c_datetime_to_timezone (&value, rules, &value) == 0);
        assert (c_datetime_get_timezone_abbreviation (&value, rules, &abbreviation) == 0 &&
                strcmp (abbreviation, "EST") == 0);
        assert (c_datetime_is_daylight_savings (&value, rules, &isDst) == 0 && !isDst);
        assert (c_datetime_parse_iso8601 (c_string_view_from_cstr ("2020-07-15T12:00:00Z"), &value, &errorOffset) == 0);
        assert (c_datetime_get_timezone_abbreviation (&value, rules, &abbreviation) == 0 &&
                strcmp (abbreviation, "EDT") == 0);
        assert (c_datetime_is_daylight_savings (&value, rules, &isDst) == 0 && isDst);
        c_timezone_rules_free (rules);
    }
    return 0;
}
