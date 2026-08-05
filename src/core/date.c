#include "date.h"

#include "memory.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static bool c_date_leap_year (int32_t year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static uint32_t c_date_days_in_month_impl (int32_t year, uint32_t month)
{
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && c_date_leap_year (year))
        return 29;
    return days[month - 1];
}

static int64_t c_date_days_from_civil (int32_t year, uint32_t month, uint32_t day)
{
    int64_t  era;
    uint32_t yearOfEra;
    uint32_t dayOfYear;
    uint32_t dayOfEra;
    int32_t  monthOffset;

    year -= month <= 2;
    era = (year >= 0 ? year : year - 399) / 400;
    yearOfEra = (uint32_t)(year - era * 400);
    monthOffset = (int32_t)month + (month > 2 ? -3 : 9);
    dayOfYear = (153 * (uint32_t)monthOffset + 2) / 5 + day - 1;
    dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
    return era * 146097 + (int64_t)dayOfEra - 719468;
}

static void c_date_civil_from_days (int64_t days, int32_t* year, uint32_t* month, uint32_t* day)
{
    int64_t  era;
    uint32_t yearOfEra;
    uint32_t dayOfYear;
    uint32_t dayOfEra;
    uint32_t monthPrime;
    int32_t  monthValue;

    days += 719468;
    era = (days >= 0 ? days : days - 146096) / 146097;
    dayOfEra = (uint32_t)(days - era * 146097);
    yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
    *year = (int32_t)(yearOfEra + era * 400);
    dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
    monthPrime = (5 * dayOfYear + 2) / 153;
    *day = dayOfYear - (153 * monthPrime + 2) / 5 + 1;
    monthValue = (int32_t)monthPrime + (monthPrime < 10 ? 3 : -9);
    *month = (uint32_t)monthValue;
    *year += *month <= 2;
}

bool c_date_init (CDate* date, int32_t year, uint32_t month, uint32_t day)
{
    if (date == NULL || year < 1 || year > 9999 || month < 1 || month > 12 || day < 1 ||
        day > c_date_days_in_month_impl (year, month))
        return false;
    date->year = year;
    date->month = (uint8_t)month;
    date->day = (uint8_t)day;
    return true;
}

static bool c_date_init_today (CDate* date, bool local)
{
    time_t     now;
    struct tm* brokenDown;
    CDate      result;

    if (date == NULL) {
        errno = EINVAL;
        return false;
    }
    now = time (NULL);
    if (now == (time_t)-1) {
        errno = EIO;
        return false;
    }
    brokenDown = local ? localtime (&now) : gmtime (&now);
    if (brokenDown == NULL || !c_date_init (&result, brokenDown->tm_year + 1900, (uint32_t)brokenDown->tm_mon + 1,
                                            (uint32_t)brokenDown->tm_mday)) {
        errno = EIO;
        return false;
    }
    *date = result;
    return true;
}

bool c_date_init_today_utc (CDate* date)
{
    return c_date_init_today (date, false);
}

bool c_date_init_today_local (CDate* date)
{
    return c_date_init_today (date, true);
}

bool c_date_init_unix_seconds (CDate* date, int64_t unixSeconds)
{
    CDate    result;
    int64_t  days;
    int32_t  year;
    uint32_t month;
    uint32_t day;

    if (date == NULL) {
        errno = EINVAL;
        return false;
    }
    days = unixSeconds / 86400;
    if (unixSeconds < 0 && unixSeconds % 86400 != 0)
        --days;
    c_date_civil_from_days (days, &year, &month, &day);
    if (!c_date_init (&result, year, month, day)) {
        errno = ERANGE;
        return false;
    }
    *date = result;
    return true;
}

void c_date_clear (CDate* date)
{
    if (date != NULL) {
        date->year = 0;
        date->month = 0;
        date->day = 0;
    }
}

bool c_date_is_leap_year (int32_t year)
{
    return year >= 1 && year <= 9999 && c_date_leap_year (year);
}

bool c_date_is_valid_year (int32_t year)
{
    return year >= 1 && year <= 9999;
}

bool c_date_is_valid_month (uint32_t month)
{
    return month >= 1 && month <= 12;
}

bool c_date_is_valid_day (uint32_t day)
{
    return day >= 1 && day <= 31;
}

bool c_date_is_valid_weekday (uint32_t weekday)
{
    return weekday >= 1 && weekday <= 7;
}

uint32_t c_date_days_in_month (int32_t year, uint32_t month)
{
    if (year < 1 || year > 9999 || month < 1 || month > 12)
        return 0;
    return c_date_days_in_month_impl (year, month);
}

int c_date_get_days_in_month (int32_t year, uint32_t month, uint32_t* days)
{
    uint32_t result;

    if (days == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_date_days_in_month (year, month);
    if (result == 0) {
        errno = EINVAL;
        return -1;
    }
    *days = result;
    return 0;
}

bool c_date_is_valid (const CDate* date)
{
    return date != NULL && date->year >= 1 && date->year <= 9999 && date->month >= 1 && date->month <= 12 &&
           date->day >= 1 && date->day <= c_date_days_in_month_impl (date->year, date->month);
}

bool c_date_valid (const CDate* date)
{
    return c_date_is_valid (date);
}

bool c_date_valid_dmy (int32_t year, uint32_t month, uint32_t day)
{
    CDate date;

    return c_date_init (&date, year, month, day);
}

bool c_date_valid_julian (uint32_t julian)
{
    return julian >= UINT32_C (1) && julian <= UINT32_C (3652059);
}

bool c_date_valid_year (int32_t year)
{
    return c_date_is_valid_year (year);
}

bool c_date_valid_month (uint32_t month)
{
    return c_date_is_valid_month (month);
}

bool c_date_valid_day (uint32_t day)
{
    return c_date_is_valid_day (day);
}

bool c_date_valid_weekday (uint32_t weekday)
{
    return c_date_is_valid_weekday (weekday);
}

int c_date_get_year (const CDate* date, int32_t* year)
{
    if (!c_date_is_valid (date) || year == NULL) {
        errno = EINVAL;
        return -1;
    }
    *year = date->year;
    return 0;
}

int c_date_get_month (const CDate* date, uint32_t* month)
{
    if (!c_date_is_valid (date) || month == NULL) {
        errno = EINVAL;
        return -1;
    }
    *month = date->month;
    return 0;
}

int c_date_get_day (const CDate* date, uint32_t* day)
{
    if (!c_date_is_valid (date) || day == NULL) {
        errno = EINVAL;
        return -1;
    }
    *day = date->day;
    return 0;
}

int c_date_get_weekday (const CDate* date, uint32_t* weekday)
{
    int32_t              year;
    uint32_t             month;
    static const uint8_t offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    uint32_t             sundayBased;

    if (!c_date_is_valid (date) || weekday == NULL) {
        errno = EINVAL;
        return -1;
    }
    year = date->year;
    month = date->month;
    if (month < 3)
        --year;
    sundayBased = (uint32_t)((year + year / 4 - year / 100 + year / 400 + offsets[month - 1] + date->day) % 7);
    *weekday = sundayBased == 0 ? 7 : sundayBased;
    return 0;
}

int c_date_get_day_of_year (const CDate* date, uint32_t* dayOfYear)
{
    uint32_t result;
    uint32_t month;

    if (!c_date_is_valid (date) || dayOfYear == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = date->day;
    for (month = 1; month < date->month; ++month)
        result += c_date_days_in_month_impl (date->year, month);
    *dayOfYear = result;
    return 0;
}

bool c_date_is_first_of_month (const CDate* date)
{
    if (!c_date_is_valid (date)) {
        errno = EINVAL;
        return false;
    }
    return date->day == 1;
}

bool c_date_is_last_of_month (const CDate* date)
{
    if (!c_date_is_valid (date)) {
        errno = EINVAL;
        return false;
    }
    return date->day == c_date_days_in_month_impl (date->year, date->month);
}

int c_date_get_iso_week (const CDate* date, uint32_t* week)
{
    uint32_t dayOfYear;
    uint32_t weekday;
    uint32_t daysInYear;
    int32_t  year;
    CDate    firstDay;
    uint32_t firstWeekday;

    if (!c_date_is_valid (date) || week == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_date_get_day_of_year (date, &dayOfYear) != 0 || c_date_get_weekday (date, &weekday) != 0)
        return -1;
    *week = (dayOfYear - weekday + 10) / 7;
    if (*week < 1) {
        year = date->year - 1;
        if (!c_date_init (&firstDay, year, 12, 31)) {
            errno = ERANGE;
            return -1;
        }
        return c_date_get_iso_week (&firstDay, week);
    }
    daysInYear = c_date_leap_year (date->year) ? 366 : 365;
    if (*week == 53) {
        if (!c_date_init (&firstDay, date->year, 1, 1) || c_date_get_weekday (&firstDay, &firstWeekday) != 0) {
            errno = ERANGE;
            return -1;
        }
        if (firstWeekday != 4 && !(firstWeekday == 3 && daysInYear == 366))
            *week = 1;
    }
    return 0;
}

int c_date_get_week_number (const CDate* date, bool mondayFirst, uint32_t* week)
{
    CDate    firstDay;
    uint32_t firstWeekday;
    uint32_t firstWeek;
    uint32_t dayOfYear;

    if (!c_date_is_valid (date) || week == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!c_date_init (&firstDay, date->year, 1, 1) || c_date_get_weekday (&firstDay, &firstWeekday) != 0 ||
        c_date_get_day_of_year (date, &dayOfYear) != 0) {
        errno = ERANGE;
        return -1;
    }
    firstWeek = mondayFirst ? (1 + 7 - firstWeekday) % 7 : (7 - firstWeekday) % 7;
    dayOfYear--;
    *week = dayOfYear < firstWeek ? 0 : (dayOfYear - firstWeek) / 7 + 1;
    return 0;
}

int c_date_get_week_of_year (const CDate* date, uint32_t firstWeekday, uint32_t* week)
{
    CDate    firstDay;
    uint32_t firstDayWeekday;
    uint32_t firstWeek;
    uint32_t dayOfYear;

    if (!c_date_is_valid (date) || !c_date_is_valid_weekday (firstWeekday) || week == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!c_date_init (&firstDay, date->year, 1, 1) || c_date_get_weekday (&firstDay, &firstDayWeekday) != 0 ||
        c_date_get_day_of_year (date, &dayOfYear) != 0) {
        errno = ERANGE;
        return -1;
    }
    firstWeek = (firstWeekday + 7 - firstDayWeekday) % 7;
    dayOfYear--;
    *week = dayOfYear < firstWeek ? 0 : (dayOfYear - firstWeek) / 7 + 1;
    return 0;
}

int c_date_get_monday_week_of_year (const CDate* date, uint32_t* week)
{
    return c_date_get_week_number (date, true, week);
}

int c_date_get_sunday_week_of_year (const CDate* date, uint32_t* week)
{
    return c_date_get_week_number (date, false, week);
}

int c_date_get_iso8601_week_of_year (const CDate* date, uint32_t* week)
{
    return c_date_get_iso_week (date, week);
}

int c_date_get_weeks_in_year (int32_t year, bool mondayFirst, uint32_t* weeks)
{
    CDate    lastDay;
    uint32_t lastWeek;

    if (weeks == NULL || !c_date_init (&lastDay, year, 12, 31)) {
        errno = EINVAL;
        return -1;
    }
    if (c_date_get_week_number (&lastDay, mondayFirst, &lastWeek) != 0)
        return -1;
    *weeks = lastWeek;
    return 0;
}

int c_date_get_monday_weeks_in_year (int32_t year, uint32_t* weeks)
{
    return c_date_get_weeks_in_year (year, true, weeks);
}

int c_date_get_sunday_weeks_in_year (int32_t year, uint32_t* weeks)
{
    return c_date_get_weeks_in_year (year, false, weeks);
}

int c_date_get_julian (const CDate* date, uint32_t* julian)
{
    int64_t value;

    if (!c_date_is_valid (date) || julian == NULL) {
        errno = EINVAL;
        return -1;
    }
    value = c_date_days_from_civil (date->year, date->month, date->day) + INT64_C (719163);
    if (value < 1 || value > UINT32_MAX) {
        errno = ERANGE;
        return -1;
    }
    *julian = (uint32_t)value;
    return 0;
}

bool c_date_init_julian (CDate* date, uint32_t julian)
{
    int64_t  serial;
    int64_t  minimum;
    int64_t  maximum;
    int32_t  year;
    uint32_t month;
    uint32_t day;

    if (date == NULL) {
        errno = EINVAL;
        return false;
    }
    minimum = c_date_days_from_civil (1, 1, 1) + INT64_C (719163);
    maximum = c_date_days_from_civil (9999, 12, 31) + INT64_C (719163);
    if (julian < (uint32_t)minimum || julian > (uint32_t)maximum) {
        errno = ERANGE;
        return false;
    }
    serial = (int64_t)julian - INT64_C (719163);
    c_date_civil_from_days (serial, &year, &month, &day);
    date->year = year;
    date->month = (uint8_t)month;
    date->day = (uint8_t)day;
    return true;
}

int c_date_compare (const CDate* left, const CDate* right)
{
    if (left == NULL || right == NULL)
        return 0;
    if (left->year != right->year)
        return left->year < right->year ? -1 : 1;
    if (left->month != right->month)
        return left->month < right->month ? -1 : 1;
    if (left->day != right->day)
        return left->day < right->day ? -1 : 1;
    return 0;
}

bool c_date_equal (const CDate* left, const CDate* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return false;
    }
    return left->year == right->year && left->month == right->month && left->day == right->day;
}

size_t c_date_hash (const CDate* date)
{
    uint32_t hash;

    if (date == NULL) {
        errno = EINVAL;
        return 0;
    }
    hash = UINT32_C (2166136261);
    hash ^= (uint32_t)date->year;
    hash *= UINT32_C (16777619);
    hash ^= date->month;
    hash *= UINT32_C (16777619);
    hash ^= date->day;
    hash *= UINT32_C (16777619);
    return (size_t)hash;
}

int c_date_days_between (const CDate* left, const CDate* right, int64_t* days)
{
    if (!c_date_is_valid (left) || !c_date_is_valid (right) || days == NULL) {
        errno = EINVAL;
        return -1;
    }
    *days = c_date_days_from_civil (right->year, right->month, right->day) -
            c_date_days_from_civil (left->year, left->month, left->day);
    return 0;
}

bool c_date_clamp (CDate* date, const CDate* minimum, const CDate* maximum)
{
    if (!c_date_is_valid (date) || !c_date_is_valid (minimum) || !c_date_is_valid (maximum)) {
        errno = EINVAL;
        return false;
    }
    if (c_date_compare (minimum, maximum) > 0) {
        errno = EINVAL;
        return false;
    }
    if (c_date_compare (date, minimum) < 0)
        *date = *minimum;
    else if (c_date_compare (date, maximum) > 0)
        *date = *maximum;
    return true;
}

bool c_date_order (CDate* left, CDate* right)
{
    CDate temporary;

    if (!c_date_is_valid (left) || !c_date_is_valid (right)) {
        errno = EINVAL;
        return false;
    }
    if (c_date_compare (left, right) <= 0)
        return true;
    temporary = *left;
    *left = *right;
    *right = temporary;
    return true;
}

int c_date_to_struct_tm (const CDate* date, struct tm* result)
{
    struct tm converted;
    uint32_t  weekday;
    uint32_t  dayOfYear;

    if (!c_date_is_valid (date) || result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_date_get_weekday (date, &weekday) != 0 || c_date_get_day_of_year (date, &dayOfYear) != 0)
        return -1;
    converted = (struct tm){0};
    converted.tm_year = date->year - 1900;
    converted.tm_mon = (int)date->month - 1;
    converted.tm_mday = date->day;
    converted.tm_yday = (int)dayOfYear - 1;
    converted.tm_wday = weekday == 7 ? 0 : (int)weekday;
    converted.tm_isdst = -1;
    *result = converted;
    return 0;
}

int c_date_format_pattern (const CDate* date, CStringView pattern, char** text, size_t* size)
{
    struct tm converted;
    char*     format;
    char*     output;
    size_t    capacity = 64;
    size_t    length;

    if (!c_date_is_valid (date) || pattern.data == NULL || text == NULL || size == NULL ||
        memchr (pattern.data, '\0', pattern.size) != NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_date_to_struct_tm (date, &converted) != 0)
        return -1;
    if (pattern.size == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    format = c_malloc (pattern.size + 1);
    if (format == NULL)
        return -1;
    memcpy (format, pattern.data, pattern.size);
    format[pattern.size] = '\0';
    if (pattern.size == 0) {
        c_free (format);
        output = c_malloc (1);
        if (output == NULL)
            return -1;
        output[0] = '\0';
        *text = output;
        *size = 0;
        return 0;
    }
    for (;;) {
        output = c_malloc (capacity);
        if (output == NULL) {
            c_free (format);
            return -1;
        }
        length = strftime (output, capacity, format, &converted);
        if (length != 0) {
            c_free (format);
            *text = output;
            *size = length;
            return 0;
        }
        c_free (output);
        if (capacity > SIZE_MAX / 2 || capacity >= 1024 * 1024) {
            c_free (format);
            errno = ERANGE;
            return -1;
        }
        capacity *= 2;
    }
}

int c_date_format (const CDate* date, CStringView pattern, char** text, size_t* size)
{
    return c_date_format_pattern (date, pattern, text, size);
}

int c_date_format_iso8601 (const CDate* date, char** text, size_t* size)
{
    char* result;
    int   length;

    if (!c_date_is_valid (date) || text == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_malloc (11);
    if (result == NULL)
        return -1;
    length = snprintf (result, 11, "%04d-%02u-%02u", date->year, (unsigned int)date->month, (unsigned int)date->day);
    if (length != 10) {
        c_free (result);
        errno = ERANGE;
        return -1;
    }
    *text = result;
    *size = 10;
    return 0;
}

int c_date_parse_iso8601 (CStringView text, CDate* date, size_t* errorOffset)
{
    CDate    result;
    int32_t  year;
    uint32_t month;
    uint32_t day;
    size_t   index;

    if (date == NULL || (text.data == NULL && text.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (errorOffset != NULL)
        *errorOffset = 0;
    if (text.size != 10) {
        if (errorOffset != NULL)
            *errorOffset = text.size < 10 ? text.size : 10;
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index != text.size; ++index) {
        if ((index == 4 || index == 7) ? text.data[index] != '-' : (text.data[index] < '0' || text.data[index] > '9')) {
            if (errorOffset != NULL)
                *errorOffset = index;
            errno = EINVAL;
            return -1;
        }
    }
    year = (int32_t)(text.data[0] - '0') * 1000 + (int32_t)(text.data[1] - '0') * 100 +
           (int32_t)(text.data[2] - '0') * 10 + (int32_t)(text.data[3] - '0');
    month = (uint32_t)(text.data[5] - '0') * 10 + (uint32_t)(text.data[6] - '0');
    day = (uint32_t)(text.data[8] - '0') * 10 + (uint32_t)(text.data[9] - '0');
    if (!c_date_init (&result, year, month, day)) {
        if (errorOffset != NULL)
            *errorOffset = 5;
        errno = EINVAL;
        return -1;
    }
    *date = result;
    if (errorOffset != NULL)
        *errorOffset = text.size;
    return 0;
}

int c_date_from_iso8601 (CStringView text, CDate* date, size_t* errorOffset)
{
    return c_date_parse_iso8601 (text, date, errorOffset);
}

bool c_date_add_days (CDate* date, int64_t days)
{
    int64_t  serial;
    int64_t  target;
    int64_t  minimum;
    int64_t  maximum;
    int32_t  year;
    uint32_t month;
    uint32_t day;

    if (!c_date_is_valid (date)) {
        errno = EINVAL;
        return false;
    }
    serial = c_date_days_from_civil (date->year, date->month, date->day);
    if ((days > 0 && serial > INT64_MAX - days) || (days < 0 && serial < INT64_MIN - days)) {
        errno = ERANGE;
        return false;
    }
    target = serial + days;
    minimum = c_date_days_from_civil (1, 1, 1);
    maximum = c_date_days_from_civil (9999, 12, 31);
    if (target < minimum || target > maximum) {
        errno = ERANGE;
        return false;
    }
    serial = target;
    c_date_civil_from_days (serial, &year, &month, &day);
    if (year < 1 || year > 9999) {
        errno = ERANGE;
        return false;
    }
    date->year = year;
    date->month = (uint8_t)month;
    date->day = (uint8_t)day;
    return true;
}

bool c_date_add_months (CDate* date, int64_t months)
{
    int64_t  monthIndex;
    int64_t  targetIndex;
    int64_t  targetYear;
    uint32_t targetMonth;
    uint32_t targetDay;

    if (!c_date_is_valid (date)) {
        errno = EINVAL;
        return false;
    }
    monthIndex = ((int64_t)date->year - 1) * 12 + ((int64_t)date->month - 1);
    if ((months > 0 && monthIndex > INT64_MAX - months) || (months < 0 && monthIndex < INT64_MIN - months)) {
        errno = ERANGE;
        return false;
    }
    targetIndex = monthIndex + months;
    targetYear = targetIndex / 12 + 1;
    targetMonth = (uint32_t)(targetIndex % 12) + 1;
    if (targetYear < 1 || targetYear > 9999) {
        errno = ERANGE;
        return false;
    }
    targetDay = date->day;
    if (targetDay > c_date_days_in_month ((int32_t)targetYear, targetMonth))
        targetDay = c_date_days_in_month ((int32_t)targetYear, targetMonth);
    date->year = (int32_t)targetYear;
    date->month = (uint8_t)targetMonth;
    date->day = (uint8_t)targetDay;
    return true;
}

bool c_date_add_years (CDate* date, int64_t years)
{
    int64_t  targetYear;
    uint32_t targetDay;

    if (!c_date_is_valid (date)) {
        errno = EINVAL;
        return false;
    }
    if ((years > 0 && date->year > INT64_MAX - years) || (years < 0 && date->year < INT64_MIN - years)) {
        errno = ERANGE;
        return false;
    }
    targetYear = (int64_t)date->year + years;
    if (targetYear < 1 || targetYear > 9999) {
        errno = ERANGE;
        return false;
    }
    targetDay = date->day;
    if (targetDay > c_date_days_in_month ((int32_t)targetYear, date->month))
        targetDay = c_date_days_in_month ((int32_t)targetYear, date->month);
    date->year = (int32_t)targetYear;
    date->day = (uint8_t)targetDay;
    return true;
}
