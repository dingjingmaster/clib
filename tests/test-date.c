#include <clib/date.h>
#include <clib/memory.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

int main (void)
{
    CDate     date;
    CDate     other;
    int64_t   days;
    uint32_t  weekday;
    uint32_t  julian;
    int32_t   year;
    uint32_t  month;
    uint32_t  day;
    uint32_t  week;
    struct tm brokenDown;
    char*     formatted;
    char      keep[] = "keep";
    size_t    formattedSize;
    size_t    errorOffset;

    assert (c_date_init (&date, 2000, 2, 29));
    assert (c_date_is_leap_year (2000));
    assert (!c_date_is_leap_year (1900));
    assert (!c_date_is_leap_year (0));
    assert (c_date_is_valid_year (2000) && !c_date_is_valid_year (0));
    assert (c_date_is_valid_month (12) && !c_date_is_valid_month (13));
    assert (c_date_is_valid_day (31) && !c_date_is_valid_day (32));
    assert (c_date_is_valid_weekday (7) && !c_date_is_valid_weekday (8));
    assert (c_date_days_in_month (2000, 2) == 29);
    assert (c_date_days_in_month (1900, 2) == 28);
    assert (c_date_days_in_month (2000, 13) == 0);
    assert (c_date_get_days_in_month (2000, 2, &month) == 0 && month == 29);
    errno = 0;
    assert (c_date_get_days_in_month (2000, 2, NULL) == -1 && errno == EINVAL);
    assert (c_date_is_valid (&date));
    assert (c_date_valid (&date) && c_date_valid_dmy (2000, 2, 29) && !c_date_valid_dmy (1900, 2, 29));
    assert (c_date_valid_julian (730179) && !c_date_valid_julian (0));
    assert (c_date_valid_year (2000) && c_date_valid_month (12) && c_date_valid_day (31) && c_date_valid_weekday (7));
    assert (c_date_get_year (&date, &year) == 0 && year == 2000);
    errno = 0;
    assert (c_date_get_year (&date, NULL) == -1 && errno == EINVAL);
    assert (c_date_get_month (&date, &month) == 0 && month == 2);
    errno = 0;
    assert (c_date_get_month (&date, NULL) == -1 && errno == EINVAL);
    assert (c_date_get_day (&date, &day) == 0 && day == 29);
    errno = 0;
    assert (c_date_get_day (&date, NULL) == -1 && errno == EINVAL);
    assert (c_date_get_weekday (&date, &weekday) == 0 && weekday == 2);
    errno = 0;
    assert (c_date_get_weekday (&date, NULL) == -1 && errno == EINVAL);
    assert (c_date_get_day_of_year (&date, &weekday) == 0 && weekday == 60);
    errno = 0;
    assert (c_date_get_day_of_year (&date, NULL) == -1 && errno == EINVAL);
    assert (c_date_to_struct_tm (&date, &brokenDown) == 0 && brokenDown.tm_year == 100 && brokenDown.tm_mon == 1 &&
            brokenDown.tm_mday == 29 && brokenDown.tm_yday == 59 && brokenDown.tm_wday == 2 &&
            brokenDown.tm_hour == 0 && brokenDown.tm_isdst == -1);
    assert (c_date_format (&date, c_string_view_from_cstr ("%Y-%m-%d"), &formatted, &formattedSize) == 0 &&
            formattedSize == 10 && strcmp (formatted, "2000-02-29") == 0);
    c_free (formatted);
    assert (c_date_format_iso8601 (&date, &formatted, &formattedSize) == 0 && formattedSize == 10 &&
            strcmp (formatted, "2000-02-29") == 0);
    c_free (formatted);
    assert (c_date_parse_iso8601 (c_string_view_from_cstr ("2000-02-29"), &other, &errorOffset) == 0 &&
            c_date_equal (&date, &other) && errorOffset == 10);
    assert (c_date_from_iso8601 (c_string_view_from_cstr ("2000-02-29"), &other, &errorOffset) == 0 &&
            c_date_equal (&date, &other));
    other = date;
    assert (c_date_parse_iso8601 (c_string_view_from_cstr ("2000-02-30"), &other, &errorOffset) == -1 &&
            c_date_equal (&date, &other) && errorOffset == 5);
    assert (c_date_parse_iso8601 (c_string_view_from_cstr ("2000-02-29"), &other, NULL) == 0 &&
            c_date_equal (&date, &other));
    assert (c_date_parse_iso8601 (c_string_view_from_cstr ("2000-02-30"), &other, NULL) == -1 &&
            c_date_equal (&date, &other));
    assert (!c_date_is_first_of_month (&date));
    assert (c_date_is_last_of_month (&date));
    assert (c_date_get_iso_week (&date, &week) == 0 && week == 9);
    errno = 0;
    assert (c_date_get_iso_week (&date, NULL) == -1 && errno == EINVAL);
    assert (c_date_get_week_number (&date, false, &week) == 0 && week == 9);
    errno = 0;
    assert (c_date_get_week_number (&date, false, NULL) == -1 && errno == EINVAL);
    assert (c_date_get_week_number (&date, true, &week) == 0 && week == 9);
    assert (c_date_get_week_of_year (&date, 3, &week) == 0 && week == 8);
    assert (c_date_get_monday_week_of_year (&date, &week) == 0 && week == 9);
    assert (c_date_get_sunday_week_of_year (&date, &week) == 0 && week == 9);
    assert (c_date_get_iso8601_week_of_year (&date, &week) == 0 && week == 9);
    assert (c_date_get_monday_weeks_in_year (2024, &week) == 0 && week == 53);
    assert (c_date_get_sunday_weeks_in_year (2023, &week) == 0 && week == 53);
    assert (c_date_get_julian (&date, &julian) == 0 && julian == 730179);
    errno = 0;
    assert (c_date_get_julian (&date, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_date_to_struct_tm (&date, NULL) == -1 && errno == EINVAL);
    formatted = keep;
    formattedSize = 4;
    errno = 0;
    assert (c_date_format (&date, c_string_view_from_cstr ("%F"), NULL, &formattedSize) == -1 && errno == EINVAL &&
            formatted == keep && formattedSize == 4);
    errno = 0;
    assert (c_date_format (&date, c_string_view_from_cstr ("%F"), &formatted, NULL) == -1 && errno == EINVAL &&
            formatted == keep);
    errno = 0;
    assert (c_date_format_iso8601 (&date, NULL, &formattedSize) == -1 && errno == EINVAL && formattedSize == 4);
    formatted = NULL;
    assert (c_date_init_julian (&other, julian));
    assert (c_date_equal (&date, &other));
    errno = 0;
    assert (c_date_get_weekday (NULL, &weekday) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_date_get_week_number (NULL, false, &week) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_date_get_day_of_year (NULL, &weekday) == -1 && errno == EINVAL);
    assert (!c_date_init (&other, 1900, 2, 29));
    assert (c_date_init (&other, 2000, 3, 1));
    assert (c_date_compare (&date, &other) < 0);
    assert (!c_date_equal (&date, &other));
    assert (c_date_days_between (&date, &other, &days) == 0 && days == 1);
    errno = 0;
    assert (c_date_days_between (&date, &other, NULL) == -1 && errno == EINVAL);
    assert (c_date_add_days (&date, -1));
    assert (date.year == 2000 && date.month == 2 && date.day == 28);
    errno = 0;
    assert (!c_date_add_days (NULL, 0) && errno == EINVAL);
    assert (c_date_add_days (&date, 2));
    assert (c_date_compare (&date, &other) == 0);
    errno = 0;
    assert (!c_date_add_days (&date, INT64_MAX) && errno == ERANGE && c_date_compare (&date, &other) == 0);
    assert (c_date_init (&date, 1999, 12, 31));
    assert (c_date_init (&other, 2000, 1, 1));
    assert (c_date_clamp (&date, &other, &other) && c_date_equal (&date, &other));
    assert (c_date_init (&date, 2000, 3, 1));
    assert (c_date_init (&other, 2000, 2, 1));
    assert (c_date_order (&date, &other) && date.month == 2 && other.month == 3);
    errno = 0;
    assert (!c_date_clamp (&date, &other, &date) && errno == EINVAL);
    assert (c_date_init (&date, 2000, 1, 31));
    assert (c_date_is_last_of_month (&date));
    assert (c_date_is_first_of_month (&date) == false);
    assert (c_date_add_months (&date, 1));
    assert (date.year == 2000 && date.month == 2 && date.day == 29);
    assert (c_date_add_months (&date, -1));
    assert (date.year == 2000 && date.month == 1 && date.day == 29);
    errno = 0;
    assert (!c_date_add_months (NULL, 0) && errno == EINVAL);
    other = date;
    errno = 0;
    assert (!c_date_add_months (&date, INT64_MAX) && errno == ERANGE && c_date_equal (&date, &other));
    assert (c_date_add_years (&date, 1));
    assert (date.year == 2001 && date.month == 1 && date.day == 29);
    assert (c_date_init (&date, 2000, 2, 29));
    assert (c_date_add_years (&date, 1));
    assert (date.year == 2001 && date.month == 2 && date.day == 28);
    other = date;
    errno = 0;
    assert (!c_date_add_years (&date, INT64_MAX) && errno == ERANGE);
    assert (c_date_equal (&date, &other));
    assert (c_date_equal (&date, &other));
    assert (c_date_hash (&date) == c_date_hash (&other));
    other = date;
    assert (!c_date_add_days (&date, INT64_MAX));
    assert (c_date_compare (&date, &other) == 0);
    assert (c_date_init (&date, 9999, 12, 31));
    other = date;
    errno = 0;
    assert (!c_date_add_days (&date, 1) && errno == ERANGE);
    assert (c_date_compare (&date, &other) == 0);
    assert (c_date_init (&date, 1, 1, 1));
    assert (c_date_is_first_of_month (&date));
    assert (c_date_get_iso_week (&date, &week) == 0 && week == 1);
    assert (c_date_get_week_number (&date, false, &week) == 0 && week == 0);
    assert (c_date_get_week_number (&date, true, &week) == 0 && week == 1);
    other = date;
    errno = 0;
    assert (!c_date_add_days (&date, -1) && errno == ERANGE);
    assert (c_date_compare (&date, &other) == 0);
    errno = 0;
    assert (!c_date_equal (NULL, &date) && errno == EINVAL);
    errno = 0;
    assert (c_date_hash (NULL) == 0 && errno == EINVAL);
    assert (c_date_init_today_utc (&date) && c_date_is_valid (&date));
    assert (c_date_init_today_local (&date) && c_date_is_valid (&date));
    assert (c_date_init_unix_seconds (&date, 0) && date.year == 1970 && date.month == 1 && date.day == 1);
    assert (c_date_init_unix_seconds (&date, -1) && date.year == 1969 && date.month == 12 && date.day == 31);
    {
        CDate before = date;
        errno = 0;
        assert (!c_date_init_unix_seconds (&date, INT64_MAX) && errno == ERANGE && c_date_equal (&date, &before));
    }
    errno = 0;
    assert (!c_date_init_today_utc (NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_date_init_unix_seconds (NULL, 0) && errno == EINVAL);
    c_date_clear (&date);
    assert (!c_date_is_valid (&date));
    return 0;
}
