#ifndef CLIB_UNICODE_H
#define CLIB_UNICODE_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 判断数值是否为 Unicode 标量值。
 * @param codePoint: 待检查的数值。
 * @return 小于等于 U+10FFFF 且不属于 UTF-16 代理项范围时返回 true。
 */
C_API bool c_unicode_is_scalar (uint32_t codePoint);

/**
 * @brief 判断数值是否为 Unicode 非字符。
 * @param codePoint: 待检查的数值。
 * @return 属于 U+FDD0..U+FDEF 或每个平面末尾两个码点时返回 true。
 */
C_API bool c_unicode_is_noncharacter (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode White_Space 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于规范 White_Space 集合时返回 true，否则返回 false。
 */
C_API bool c_unicode_is_whitespace (uint32_t codePoint);

C_END_EXTERN_C

#endif
