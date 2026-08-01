#ifndef CLIB_UTF8_H
#define CLIB_UTF8_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 判断字节视图是否为有效 UTF-8。
 * @param text: 待检查的 UTF-8 字节视图。
 * @return 全部字节组成有效 UTF-8 时返回 true，否则返回 false。
 */
C_API bool c_utf8_validate (CStringView text);

/**
 * @brief 解码字节视图开头的一个 UTF-8 码点。
 * @param text: 以一个完整 UTF-8 码点开头的字节视图。
 * @param codePoint: 接收 Unicode 码点的位置，不可为 NULL。
 * @param width: 接收该码点占用字节数的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或编码无效返回 -1 并设置 errno。
 */
C_API int c_utf8_decode (CStringView text, uint32_t* codePoint, size_t* width);

C_END_EXTERN_C

#endif
