#ifndef CLIB_TIME_H
#define CLIB_TIME_H

#include <clib/macro.h>

#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 获取不会因系统校时回退的单调时钟。
 * @param microseconds: 接收自未定义起点起经过的微秒数，不可为 NULL。
 * @return 成功返回 0；参数无效或平台时钟失败返回 -1 并设置 errno。
 */
C_API int c_time_monotonic_us (int64_t* microseconds);

/**
 * @brief 获取 Unix 实时时钟。
 * @param microseconds: 接收自 1970-01-01T00:00:00 UTC 起的微秒数，不可为 NULL。
 * @return 成功返回 0；参数无效或平台时钟失败返回 -1 并设置 errno。
 */
C_API int c_time_real_us (int64_t* microseconds);

C_END_EXTERN_C

#endif
