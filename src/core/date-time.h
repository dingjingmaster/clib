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

/** 按 UTC 日历字段初始化日期时间。 */
C_API int c_datetime_init_utc (CDateTime* dateTime, const CDate* date, uint32_t hour, uint32_t minute, uint32_t second,
                               uint32_t microsecond);
/** 按固定 UTC 偏移的日历字段初始化日期时间。 */
C_API int c_datetime_init_offset (CDateTime* dateTime, const CDate* date, uint32_t hour, uint32_t minute,
                                  uint32_t second, uint32_t microsecond, int32_t utcOffsetSeconds);
C_API int c_datetime_init_timezone (CDateTime* dateTime, const CTimeZoneRules* rules, const CDate* date, uint32_t hour,
                                    uint32_t minute, uint32_t second, uint32_t microsecond,
                                    CDateTimeLocalStatus* status);
/** 获取当前 UTC 日期时间。 */
C_API int c_datetime_now_utc (CDateTime* dateTime);
/** 从 Unix 微秒时间戳初始化 UTC 日期时间。 */
C_API int c_datetime_from_unix_us (CDateTime* dateTime, int64_t unixUs);
/** 获取 Unix 微秒时间戳。 */
C_API int c_datetime_to_unix_us (const CDateTime* dateTime, int64_t* unixUs);
/** 读取按保存偏移展开的日期。 */
C_API int c_datetime_get_date (const CDateTime* dateTime, CDate* date);
/** 读取按保存偏移展开的时分秒和微秒。 */
C_API int c_datetime_get_time (const CDateTime* dateTime, uint32_t* hour, uint32_t* minute, uint32_t* second,
                               uint32_t* microsecond);
/** @brief 获取 ISO 星期编号，周一为 1、周日为 7。 */
C_API int c_datetime_get_weekday (const CDateTime* dateTime, uint32_t* weekday);
/** @brief 获取日期在当前年份中的序号，范围为 1..366。 */
C_API int c_datetime_get_day_of_year (const CDateTime* dateTime, uint32_t* dayOfYear);
/** @brief 获取 ISO 周年和周数；周一为每周第一天。 */
C_API int c_datetime_get_iso_week (const CDateTime* dateTime, int32_t* isoYear, uint32_t* isoWeek);
/** @brief 获取当前分钟内的秒数，包含微秒小数部分。 */
C_API int c_datetime_get_seconds (const CDateTime* dateTime, double* seconds);
/** 读取保存的 UTC 偏移秒数。 */
C_API int c_datetime_get_offset (const CDateTime* dateTime, int32_t* utcOffsetSeconds);
/** 将日期时间增加微秒数。 */
C_API int c_datetime_add_us (CDateTime* dateTime, int64_t microseconds);
/** 比较两个日期时间，返回 -1、0 或 1。 */
C_API int c_datetime_compare (const CDateTime* left, const CDateTime* right);
/** 判断两个日期时间是否表示同一瞬时；参数无效时返回 false 并设置 errno。 */
C_API bool c_datetime_equal (const CDateTime* left, const CDateTime* right);
/** 计算日期时间瞬时值哈希；参数无效时返回 0 并设置 errno。 */
C_API size_t c_datetime_hash (const CDateTime* dateTime);
/** @brief 解析完整 ISO-8601 日期时间和 Z/数值 UTC 偏移。 */
C_API int c_datetime_parse_iso8601 (CStringView text, CDateTime* dateTime, size_t* errorOffset);
/** @brief 格式化为 ISO-8601 文本；结果使用 c_free() 释放。 */
C_API int c_datetime_format_iso8601 (const CDateTime* dateTime, bool includeMicroseconds, char** text, size_t* size);
/** 按受限 strftime 风格模板格式化；结果使用 c_free() 释放。 */
C_API int c_datetime_format_pattern (const CDateTime* dateTime, CStringView pattern, char** text, size_t* size);
/** @brief 使用同一瞬时值转换到命名时区的当前历史偏移。 */
C_API int c_datetime_convert_timezone (const CDateTime* source, const CTimeZoneRules* rules, CDateTime* result);
/** @brief 查询 DateTime 瞬时在命名时区中的缩写；结果借用 rules。 */
C_API int c_datetime_get_timezone_abbreviation (const CDateTime* dateTime, const CTimeZoneRules* rules,
                                                const char** abbreviation);
/** @brief 查询 DateTime 瞬时在命名时区中是否处于夏令时。 */
C_API int c_datetime_is_daylight_savings (const CDateTime* dateTime, const CTimeZoneRules* rules, bool* isDst);

C_END_EXTERN_C

#endif
