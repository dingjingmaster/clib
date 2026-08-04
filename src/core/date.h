#ifndef CLIB_DATE_H
#define CLIB_DATE_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CDate
{
    int32_t year;
    uint8_t month;
    uint8_t day;
} CDate;

/** 初始化公历日期；年份范围为 1..9999。 */
C_API bool c_date_init (CDate* date, int32_t year, uint32_t month, uint32_t day);
/** 清零日期。 */
C_API void c_date_clear (CDate* date);
/** 判断年份是否为闰年；年份范围外返回 false。 */
C_API bool c_date_is_leap_year (int32_t year);
/** 获取指定年份和月份的天数；年份或月份无效时返回 0。 */
C_API uint32_t c_date_days_in_month (int32_t year, uint32_t month);
/** 判断日期是否为合法的公历日期。 */
C_API bool c_date_is_valid (const CDate* date);
/** 获取 ISO 星期编号，周一为 1、周日为 7。 */
C_API int c_date_get_weekday (const CDate* date, uint32_t* weekday);
/** 获取日期在当前年份中的序号，范围为 1..366。 */
C_API int c_date_get_day_of_year (const CDate* date, uint32_t* dayOfYear);
/** 比较两个日期，返回 -1、0 或 1。 */
C_API int c_date_compare (const CDate* left, const CDate* right);
/** 判断两个日期是否具有相同内容；参数无效时返回 false 并设置 errno。 */
C_API bool c_date_equal (const CDate* left, const CDate* right);
/** 计算日期内容哈希值；参数无效时返回 0 并设置 errno。 */
C_API size_t c_date_hash (const CDate* date);
/** 计算 right 减 left 的天数。 */
C_API int c_date_days_between (const CDate* left, const CDate* right, int64_t* days);
/** 将日期增加 days 天。 */
C_API bool c_date_add_days (CDate* date, int64_t days);

C_END_EXTERN_C

#endif
