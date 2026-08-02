#ifndef CLIB_TIMEZONE_H
#define CLIB_TIMEZONE_H

#include <clib/macro.h>

#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 获取当前本地时区相对 UTC 的偏移。
 * @param offsetSeconds: 接收偏移秒数的位置，不可为 NULL。
 * @return 成功返回 0；参数或平台时间转换失败返回 -1 并设置 errno。
 * @note 偏移只反映当前时刻，夏令时变化由平台时区数据库处理。
 */
C_API int c_timezone_current_offset (int32_t* offsetSeconds);

C_END_EXTERN_C

#endif
