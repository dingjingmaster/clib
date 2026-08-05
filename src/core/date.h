#ifndef CLIB_DATE_H
#define CLIB_DATE_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

C_BEGIN_EXTERN_C

typedef struct _CDate
{
    int32_t year;
    uint8_t month;
    uint8_t day;
} CDate;

/** 初始化公历日期；年份范围为 1..9999。 */
C_API bool c_date_init (CDate* date, int32_t year, uint32_t month, uint32_t day);
/** 按当前 UTC 日期初始化；系统时间失败或输出无效时不修改 date。 */
C_API bool c_date_init_today_utc (CDate* date);
/** 按当前本地日期初始化；系统时间失败或输出无效时不修改 date。 */
C_API bool c_date_init_today_local (CDate* date);
/** 按 Unix 秒初始化 UTC 日期；超出年份范围时不修改 date。 */
C_API bool c_date_init_unix_seconds (CDate* date, int64_t unixSeconds);
/** 清零日期。 */
C_API void c_date_clear (CDate* date);
/** 判断年份是否为闰年；年份范围外返回 false。 */
C_API bool c_date_is_leap_year (int32_t year);
/** @brief 判断年份字段是否在支持范围内。 */
C_API bool c_date_is_valid_year (int32_t year);
/** @brief 判断月份字段是否在 1..12。 */
C_API bool c_date_is_valid_month (uint32_t month);
/** @brief 判断月份日字段是否在 1..31。 */
C_API bool c_date_is_valid_day (uint32_t day);
/** @brief 判断星期字段是否在 ISO 1..7。 */
C_API bool c_date_is_valid_weekday (uint32_t weekday);
/** 获取指定年份和月份的天数；年份或月份无效时返回 0。 */
C_API uint32_t c_date_days_in_month (int32_t year, uint32_t month);
/** @brief GLib 兼容命名入口：读取指定年份月份的天数。 */
C_API int c_date_get_days_in_month (int32_t year, uint32_t month, uint32_t* days);
/** 判断日期是否为合法的公历日期。 */
C_API bool c_date_is_valid (const CDate* date);
/** GLib 旧版兼容命名入口：判断日期是否有效。 */
C_API bool c_date_valid (const CDate* date);
/** GLib 旧版兼容命名入口：判断年月日字段组合是否有效。 */
C_API bool c_date_valid_dmy (int32_t year, uint32_t month, uint32_t day);
/** GLib 旧版兼容命名入口：判断 Julian day 是否在支持范围内。 */
C_API bool c_date_valid_julian (uint32_t julian);
/** GLib 旧版兼容命名入口：判断年份字段是否有效。 */
C_API bool c_date_valid_year (int32_t year);
/** GLib 旧版兼容命名入口：判断月份字段是否有效。 */
C_API bool c_date_valid_month (uint32_t month);
/** GLib 旧版兼容命名入口：判断日字段是否有效。 */
C_API bool c_date_valid_day (uint32_t day);
/** GLib 旧版兼容命名入口：判断星期字段是否有效。 */
C_API bool c_date_valid_weekday (uint32_t weekday);
/** 读取日期年份。 */
C_API int c_date_get_year (const CDate* date, int32_t* year);
/** 读取日期月份。 */
C_API int c_date_get_month (const CDate* date, uint32_t* month);
/** 读取日期日。 */
C_API int c_date_get_day (const CDate* date, uint32_t* day);
/** 获取 ISO 星期编号，周一为 1、周日为 7。 */
C_API int c_date_get_weekday (const CDate* date, uint32_t* weekday);
/** 获取日期在当前年份中的序号，范围为 1..366。 */
C_API int c_date_get_day_of_year (const CDate* date, uint32_t* dayOfYear);
/** 判断日期是否为所在月份的第一天。 */
C_API bool c_date_is_first_of_month (const CDate* date);
/** 判断日期是否为所在月份的最后一天。 */
C_API bool c_date_is_last_of_month (const CDate* date);
/** 获取 ISO 8601 周编号，范围为 1..53。 */
C_API int c_date_get_iso_week (const CDate* date, uint32_t* week);
/** 获取年度周号；mondayFirst 为 true 时周一为每周第一天，否则周日为每周第一天。 */
C_API int c_date_get_week_number (const CDate* date, bool mondayFirst, uint32_t* week);
/** @brief 按指定 ISO 星期起始日（1..7）获取年度周号。 */
C_API int c_date_get_week_of_year (const CDate* date, uint32_t firstWeekday, uint32_t* week);
/** @brief GLib 兼容命名入口：获取周一开始的年度周号。 */
C_API int c_date_get_monday_week_of_year (const CDate* date, uint32_t* week);
/** @brief GLib 兼容命名入口：获取周日开始的年度周号。 */
C_API int c_date_get_sunday_week_of_year (const CDate* date, uint32_t* week);
/** @brief GLib 兼容命名入口：获取 ISO 8601 年度周号。 */
C_API int c_date_get_iso8601_week_of_year (const CDate* date, uint32_t* week);
/** @brief 获取指定年份的周数；mondayFirst 为 true 时周一为周起点。 */
C_API int c_date_get_weeks_in_year (int32_t year, bool mondayFirst, uint32_t* weeks);
/** @brief 获取指定年份的周一开始周数。 */
C_API int c_date_get_monday_weeks_in_year (int32_t year, uint32_t* weeks);
/** @brief 获取指定年份的周日开始周数。 */
C_API int c_date_get_sunday_weeks_in_year (int32_t year, uint32_t* weeks);
/** 获取 Gregorian Julian day number；公元 1 年 1 月 1 日为 1。 */
C_API int c_date_get_julian (const CDate* date, uint32_t* julian);
/** 从 Gregorian Julian day number 初始化日期；无效值不修改输出。 */
C_API bool c_date_init_julian (CDate* date, uint32_t julian);
/** 比较两个日期，返回 -1、0 或 1。 */
C_API int c_date_compare (const CDate* left, const CDate* right);
/** 判断两个日期是否具有相同内容；参数无效时返回 false 并设置 errno。 */
C_API bool c_date_equal (const CDate* left, const CDate* right);
/** 计算日期内容哈希值；参数无效时返回 0 并设置 errno。 */
C_API size_t c_date_hash (const CDate* date);
/** 计算 right 减 left 的天数。 */
C_API int c_date_days_between (const CDate* left, const CDate* right, int64_t* days);
/** 将日期限制在闭区间 [minimum, maximum] 内。 */
C_API bool c_date_clamp (CDate* date, const CDate* minimum, const CDate* maximum);
/** 按日期顺序交换两个值，使 left 不晚于 right。 */
C_API bool c_date_order (CDate* left, CDate* right);
/** 将日期转换为标准 struct tm；时间字段固定为午夜且不携带夏令时信息。 */
C_API int c_date_to_struct_tm (const CDate* date, struct tm* result);
/** 按 strftime 风格日期模板格式化；结果使用 c_free() 释放。 */
C_API int c_date_format_pattern (const CDate* date, CStringView pattern, char** text, size_t* size);
/** Date 格式化兼容入口，语义等同于 c_date_format_pattern()。 */
C_API int c_date_format (const CDate* date, CStringView pattern, char** text, size_t* size);
/** 格式化为固定 ISO-8601 日期 YYYY-MM-DD；结果使用 c_free() 释放。 */
C_API int c_date_format_iso8601 (const CDate* date, char** text, size_t* size);
/** 解析严格 YYYY-MM-DD 日期；失败时保持 date 不变并返回错误偏移。 */
C_API int c_date_parse_iso8601 (CStringView text, CDate* date, size_t* errorOffset);
/** ISO-8601 日期解析兼容命名入口，语义等同于 c_date_parse_iso8601()。 */
C_API int c_date_from_iso8601 (CStringView text, CDate* date, size_t* errorOffset);
/** 将日期增加 days 天。 */
C_API bool c_date_add_days (CDate* date, int64_t days);
/** 将日期增加 months 个月；目标月份没有原日时截断到月末。 */
C_API bool c_date_add_months (CDate* date, int64_t months);
/** 将日期增加 years 年；闰日迁移到目标年份二月末。 */
C_API bool c_date_add_years (CDate* date, int64_t years);

C_END_EXTERN_C

#endif
