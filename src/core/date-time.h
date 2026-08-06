#ifndef CLIB_DATE_TIME_H
#define CLIB_DATE_TIME_H

#include <clib/date.h>
#include <clib/macro.h>
#include <clib/string-view.h>
#include <clib/time-zone.h>

#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CDateTime
{
    int64_t unixUs;
    int32_t utcOffsetSeconds;
} CDateTime;

typedef enum
{
    C_DATETIME_LOCAL_NORMAL,
    C_DATETIME_LOCAL_AMBIGUOUS,
    C_DATETIME_LOCAL_NONEXISTENT
} CDateTimeLocalStatus;

typedef enum
{
    C_DATETIME_LOCAL_CHOICE_REJECT,
    C_DATETIME_LOCAL_CHOICE_EARLIEST,
    C_DATETIME_LOCAL_CHOICE_LATEST
} CDateTimeLocalChoice;

/** 按 UTC 日历字段初始化日期时间。 */
C_API int c_datetime_init_utc (CDateTime* dateTime, const CDate* date, uint32_t hour, uint32_t minute, uint32_t second,
                               uint32_t microsecond);
/** 按固定 UTC 偏移的日历字段初始化日期时间。 */
C_API int c_datetime_init_offset (CDateTime* dateTime, const CDate* date, uint32_t hour, uint32_t minute,
                                  uint32_t second, uint32_t microsecond, int32_t utcOffsetSeconds);
/** 按调用时系统固定偏移的日历字段初始化日期时间。 */
C_API int c_datetime_init_local (CDateTime* dateTime, const CDate* date, uint32_t hour, uint32_t minute,
                                 uint32_t second, uint32_t microsecond);
C_API int c_datetime_init_timezone (CDateTime* dateTime, const CTimeZoneRules* rules, const CDate* date, uint32_t hour,
                                    uint32_t minute, uint32_t second, uint32_t microsecond,
                                    CDateTimeLocalStatus* status);
C_API int c_datetime_init_timezone_full (CDateTime* dateTime, const CTimeZoneRules* rules, const CDate* date,
                                         uint32_t hour, uint32_t minute, uint32_t second, uint32_t microsecond,
                                         CDateTimeLocalChoice choice, CDateTimeLocalStatus* status);
/** 获取当前 UTC 日期时间。 */
C_API int c_datetime_now_utc (CDateTime* dateTime);
/** 获取当前本地日期时间；偏移取调用时系统当前固定 UTC 偏移。 */
C_API int c_datetime_now_local (CDateTime* dateTime);
/** 获取当前命名时区日期时间；规则按当前瞬时查询历史偏移。 */
C_API int c_datetime_now_timezone (CDateTime* dateTime, const CTimeZoneRules* rules);
/** 初始化当前 UTC 日期的午夜。 */
C_API int c_datetime_init_today_utc (CDateTime* dateTime);
/** 初始化当前本地日期的午夜；偏移取调用时系统当前固定 UTC 偏移。 */
C_API int c_datetime_init_today_local (CDateTime* dateTime);
/** 从 Unix 微秒时间戳初始化 UTC 日期时间。 */
C_API int c_datetime_from_unix_us (CDateTime* dateTime, int64_t unixUs);
/** 从 Unix 微秒时间戳初始化带固定 UTC 偏移的日期时间。 */
C_API int c_datetime_from_unix_us_offset (CDateTime* dateTime, int64_t unixUs, int32_t utcOffsetSeconds);
/** 从 Unix 微秒时间戳按调用时系统固定偏移初始化。 */
C_API int c_datetime_from_unix_us_local (CDateTime* dateTime, int64_t unixUs);
/** 从 Unix 秒时间戳初始化 UTC 日期时间；秒值不包含小数。 */
C_API int c_datetime_from_unix_seconds (CDateTime* dateTime, int64_t unixSeconds);
/** 从 Unix 秒时间戳初始化带固定 UTC 偏移的日期时间。 */
C_API int c_datetime_from_unix_seconds_offset (CDateTime* dateTime, int64_t unixSeconds, int32_t utcOffsetSeconds);
/** 从 Unix 秒时间戳按调用时系统固定偏移初始化。 */
C_API int c_datetime_from_unix_seconds_local (CDateTime* dateTime, int64_t unixSeconds);
/** 从 Unix 秒时间戳初始化命名时区日期时间。 */
C_API int c_datetime_from_unix_seconds_timezone (CDateTime* dateTime, int64_t unixSeconds, const CTimeZoneRules* rules);
/** 从 Unix 微秒时间戳初始化命名时区日期时间。 */
C_API int c_datetime_from_unix_us_timezone (CDateTime* dateTime, int64_t unixUs, const CTimeZoneRules* rules);
/** 获取 Unix 微秒时间戳。 */
C_API int c_datetime_to_unix_us (const CDateTime* dateTime, int64_t* unixUs);
/** Unix 微秒输出兼容命名入口，语义等同于 c_datetime_to_unix_us()。 */
C_API int c_datetime_to_unix_usec (const CDateTime* dateTime, int64_t* unixUs);
/** 获取 Unix 秒时间戳；负时间按 floor 取整。 */
C_API int c_datetime_to_unix_seconds (const CDateTime* dateTime, int64_t* unixSeconds);
/** Unix 秒输出兼容命名入口，语义等同于 c_datetime_to_unix_seconds()。 */
C_API int c_datetime_to_unix (const CDateTime* dateTime, int64_t* unixSeconds);
/** 读取按保存偏移展开的日期。 */
C_API int c_datetime_get_date (const CDateTime* dateTime, CDate* date);
/** @brief 一次读取年份、月份和月份日。 */
C_API int c_datetime_get_ymd (const CDateTime* dateTime, int32_t* year, uint32_t* month, uint32_t* day);
/** 读取按保存偏移展开的年份、月份和日。 */
C_API int c_datetime_get_year (const CDateTime* dateTime, int32_t* year);
C_API int c_datetime_get_month (const CDateTime* dateTime, uint32_t* month);
C_API int c_datetime_get_day (const CDateTime* dateTime, uint32_t* day);
/** @brief GLib 兼容命名入口：读取月份中的日。 */
C_API int c_datetime_get_day_of_month (const CDateTime* dateTime, uint32_t* day);
/** 读取按保存偏移展开的时分秒和微秒。 */
C_API int c_datetime_get_time (const CDateTime* dateTime, uint32_t* hour, uint32_t* minute, uint32_t* second,
                               uint32_t* microsecond);
/** 读取按保存偏移展开的小时和分钟。 */
C_API int c_datetime_get_hour (const CDateTime* dateTime, uint32_t* hour);
C_API int c_datetime_get_minute (const CDateTime* dateTime, uint32_t* minute);
/** @brief 获取 ISO 星期编号，周一为 1、周日为 7。 */
C_API int c_datetime_get_weekday (const CDateTime* dateTime, uint32_t* weekday);
/** @brief GLib 兼容命名入口：读取星期。 */
C_API int c_datetime_get_day_of_week (const CDateTime* dateTime, uint32_t* weekday);
/** @brief 获取日期在当前年份中的序号，范围为 1..366。 */
C_API int c_datetime_get_day_of_year (const CDateTime* dateTime, uint32_t* dayOfYear);
/** @brief 获取 ISO 周年和周数；周一为每周第一天。 */
C_API int c_datetime_get_iso_week (const CDateTime* dateTime, int32_t* isoYear, uint32_t* isoWeek);
/** @brief 获取 ISO 周历年份。 */
C_API int c_datetime_get_week_numbering_year (const CDateTime* dateTime, int32_t* year);
/** @brief 获取 ISO 周历周号。 */
C_API int c_datetime_get_week_of_year (const CDateTime* dateTime, int32_t* week);
/** @brief 获取当前分钟内的秒数，包含微秒小数部分。 */
C_API int c_datetime_get_seconds (const CDateTime* dateTime, double* seconds);
/** @brief 获取当前分钟内的秒数，包含微秒小数部分。 */
C_API int c_datetime_get_second (const CDateTime* dateTime, double* second);
/** @brief 获取当前秒内的微秒部分。 */
C_API int c_datetime_get_microsecond (const CDateTime* dateTime, uint32_t* microsecond);
/** 读取保存的 UTC 偏移秒数。 */
C_API int c_datetime_get_offset (const CDateTime* dateTime, int32_t* utcOffsetSeconds);
/** @brief GLib 兼容命名入口：读取固定 UTC 偏移秒数。 */
C_API int c_datetime_get_utc_offset (const CDateTime* dateTime, int32_t* utcOffsetSeconds);
/** 将日期时间增加微秒数。 */
C_API int c_datetime_add_us (CDateTime* dateTime, int64_t microseconds);
C_API int c_datetime_add_hours (CDateTime* dateTime, int64_t hours);
C_API int c_datetime_add_minutes (CDateTime* dateTime, int64_t minutes);
C_API int c_datetime_add_seconds (CDateTime* dateTime, int64_t seconds);
/** 按保存的 UTC 偏移增加日历天数。 */
C_API int c_datetime_add_days (CDateTime* dateTime, int64_t days);
/** 按保存的 UTC 偏移增加日历周数。 */
C_API int c_datetime_add_weeks (CDateTime* dateTime, int64_t weeks);
/** 按保存的 UTC 偏移增加日历月数；目标月份没有原日时截断到月末。 */
C_API int c_datetime_add_months (CDateTime* dateTime, int64_t months);
/** 按保存的 UTC 偏移增加日历年数；闰日迁移到目标年份二月末。 */
C_API int c_datetime_add_years (CDateTime* dateTime, int64_t years);
/** 一次增加年月日时分秒；小数秒按微秒四舍五入，失败时保持原值。 */
C_API int c_datetime_add_full (CDateTime* dateTime, int64_t years, int64_t months, int64_t days, int64_t hours,
                               int64_t minutes, double seconds);
/** 比较两个日期时间，返回 -1、0 或 1。 */
C_API int c_datetime_compare (const CDateTime* left, const CDateTime* right);
/** 计算 right 减 left 的 Unix 微秒数；溢出时失败且不修改输出。 */
C_API int c_datetime_difference (const CDateTime* left, const CDateTime* right, int64_t* microseconds);
/** 判断两个日期时间是否表示同一瞬时；参数无效时返回 false 并设置 errno。 */
C_API bool c_datetime_equal (const CDateTime* left, const CDateTime* right);
/** 计算日期时间瞬时值哈希；参数无效时返回 0 并设置 errno。 */
C_API size_t c_datetime_hash (const CDateTime* dateTime);
/** @brief 解析完整 ISO-8601 日期时间和 Z/数值 UTC 偏移。 */
C_API int c_datetime_parse_iso8601 (CStringView text, CDateTime* dateTime, size_t* errorOffset);
/** ISO-8601 解析兼容命名入口，语义等同于 c_datetime_parse_iso8601()。 */
C_API int c_datetime_from_iso8601 (CStringView text, CDateTime* dateTime, size_t* errorOffset);
/** @brief 格式化为 ISO-8601 文本；结果使用 c_free() 释放。 */
C_API int c_datetime_format_iso8601 (const CDateTime* dateTime, bool includeMicroseconds, char** text, size_t* size);
/** 按受限 strftime 风格模板格式化；结果使用 c_free() 释放。 */
C_API int c_datetime_format_pattern (const CDateTime* dateTime, CStringView pattern, char** text, size_t* size);
/** @brief GLib 兼容命名入口，语义等同于 c_datetime_format_pattern()。 */
C_API int c_datetime_format (const CDateTime* dateTime, CStringView pattern, char** text, size_t* size);
/** 将同一瞬时转换到固定 UTC 偏移；结果可与输入使用同一对象。 */
C_API int c_datetime_convert_offset (const CDateTime* source, int32_t utcOffsetSeconds, CDateTime* result);
/** 将同一瞬时转换为 UTC；结果可与输入使用同一对象。 */
C_API int c_datetime_to_utc (const CDateTime* source, CDateTime* result);
/** 将同一瞬时转换为调用时系统固定偏移；结果可与输入使用同一对象。 */
C_API int c_datetime_to_local (const CDateTime* source, CDateTime* result);
/** @brief 使用同一瞬时值转换到命名时区的当前历史偏移。 */
C_API int c_datetime_convert_timezone (const CDateTime* source, const CTimeZoneRules* rules, CDateTime* result);
/** DateTime 时区转换兼容入口，语义等同于 c_datetime_convert_timezone()。 */
C_API int c_datetime_to_timezone (const CDateTime* source, const CTimeZoneRules* rules, CDateTime* result);
/** @brief 查询 DateTime 瞬时在命名时区中的缩写；结果借用 rules。 */
C_API int c_datetime_get_timezone_abbreviation (const CDateTime* dateTime, const CTimeZoneRules* rules,
                                                const char** abbreviation);
/** @brief 查询 DateTime 瞬时在命名时区中是否处于夏令时。 */
C_API int c_datetime_is_daylight_savings (const CDateTime* dateTime, const CTimeZoneRules* rules, bool* isDst);

C_END_EXTERN_C

#endif
