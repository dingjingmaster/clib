#ifndef CLIB_TIME_ZONE_H
#define CLIB_TIME_ZONE_H

#include <clib/macro.h>

#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CTimeZone
{
    int32_t offsetSeconds;
} CTimeZone;

/** 初始化 UTC 时区。 */
C_API int c_timezone_init_utc (CTimeZone* timezone);
/** 初始化固定 UTC 偏移时区。 */
C_API int c_timezone_init_fixed (CTimeZone* timezone, int32_t offsetSeconds);
/** 获取当前系统时区的当前偏移。 */
C_API int c_timezone_init_current (CTimeZone* timezone);
/** 读取固定偏移秒数。 */
C_API int c_timezone_get_offset (const CTimeZone* timezone, int32_t* offsetSeconds);

C_END_EXTERN_C

#endif
