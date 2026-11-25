#ifndef CLIB_TIME_H
#define CLIB_TIME_H

#include <clib/macro.h>

#include <stdint.h>
#include <time.h>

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

/**
 * @brief 将 Unix 时间转换为本地时间的线程安全版本。
 * @param timer: 输入的 Unix 时间戳指针。
 * @param result: 接收结果的 struct tm 结构体指针。
 * @return 成功返回指向 result 的指针；失败返回 NULL 并设置 errno。
 */
C_API struct tm* c_localtime_r (const time_t* timer, struct tm* result);

C_END_EXTERN_C

#endif
