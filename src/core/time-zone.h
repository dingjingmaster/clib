#ifndef CLIB_TIME_ZONE_H
#define CLIB_TIME_ZONE_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CTimeZone
{
    int32_t offsetSeconds;
} CTimeZone;

typedef struct _CTimeZoneRules CTimeZoneRules;

/** 初始化 UTC 时区。 */
C_API int c_timezone_init_utc (CTimeZone* timezone);
/** 初始化固定 UTC 偏移时区。 */
C_API int c_timezone_init_fixed (CTimeZone* timezone, int32_t offsetSeconds);
/** 获取当前系统时区的当前偏移。 */
C_API int c_timezone_init_current (CTimeZone* timezone);
/** 读取固定偏移秒数。 */
C_API int c_timezone_get_offset (const CTimeZone* timezone, int32_t* offsetSeconds);
/** 创建系统 zoneinfo 中的不可变命名时区规则对象。 */
C_API CTimeZoneRules* c_timezone_rules_new (const char* name);
/** 释放命名时区规则对象。 */
C_API void c_timezone_rules_free (CTimeZoneRules* rules);
/** 按 Unix 秒查询历史偏移和夏令时状态。 */
C_API int c_timezone_rules_get_offset (const CTimeZoneRules* rules, int64_t unixSeconds, int32_t* offsetSeconds,
                                       bool* isDst);
C_API int c_timezone_rules_get_offsets (const CTimeZoneRules* rules, int32_t* offsets, size_t capacity, size_t* count);

C_END_EXTERN_C

#endif
