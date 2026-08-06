#ifndef CLIB_ASCII_H
#define CLIB_ASCII_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

C_API bool c_ascii_isalnum (int value);
C_API bool c_ascii_isalpha (int value);
C_API bool c_ascii_iscntrl (int value);
C_API bool c_ascii_isdigit (int value);
C_API bool c_ascii_isgraph (int value);
C_API bool c_ascii_islower (int value);
C_API bool c_ascii_isprint (int value);
C_API bool c_ascii_ispunct (int value);
C_API bool c_ascii_isspace (int value);
C_API bool c_ascii_isupper (int value);
C_API bool c_ascii_isxdigit (int value);
C_API int  c_ascii_tolower (int value);
C_API int  c_ascii_toupper (int value);
C_API int  c_ascii_digit_value (int value);
C_API int  c_ascii_xdigit_value (int value);

/**
 * @brief 解析 locale 无关的有符号整数。
 * @param text: 输入字节视图。
 * @param base: 0 或 2 到 36 的进制。
 * @param value: 接收解析值的位置。
 * @param consumed: 可选的已消费字节数。
 * @return 成功返回 0；无数字、溢出或参数无效返回 -1 并设置 errno。
 */
C_API int c_ascii_to_int64 (CStringView text, int base, int64_t* value, size_t* consumed);

/**
 * @brief 解析 locale 无关的无符号整数。
 * @param text: 输入字节视图。
 * @param base: 0 或 2 到 36 的进制。
 * @param value: 接收解析值的位置。
 * @param consumed: 可选的已消费字节数。
 * @return 成功返回 0；负号、无数字、溢出或参数无效返回 -1 并设置 errno。
 */
C_API int c_ascii_to_uint64 (CStringView text, int base, uint64_t* value, size_t* consumed);

/**
 * @brief 解析 C locale 浮点数。
 * @param text: 输入字节视图。
 * @param value: 接收解析值的位置。
 * @param consumed: 可选的已消费字节数。
 * @return 成功返回 0；无数字、范围错误或参数无效返回 -1 并设置 errno。
 */
C_API int c_ascii_to_double (CStringView text, double* value, size_t* consumed);

/**
 * @brief 格式化有符号整数。
 * @param value: 输入值。
 * @param base: 2 到 36 的进制。
 * @param buffer: 输出缓冲区；capacity 为 0 时可以为 NULL。
 * @param capacity: 缓冲区总容量。
 * @param required: 接收不含结尾 NUL 的所需字节数。
 * @return 缓冲区足够时返回 0；不足或参数无效返回 -1 并设置 errno。
 */
C_API int c_ascii_from_int64 (int64_t value, int base, char* buffer, size_t capacity, size_t* required);

/**
 * @brief 格式化无符号整数。
 * @param value: 输入值。
 * @param base: 2 到 36 的进制。
 * @param buffer: 输出缓冲区；capacity 为 0 时可以为 NULL。
 * @param capacity: 缓冲区总容量。
 * @param required: 接收不含结尾 NUL 的所需字节数。
 * @return 缓冲区足够时返回 0；不足或参数无效返回 -1 并设置 errno。
 */
C_API int c_ascii_from_uint64 (uint64_t value, int base, char* buffer, size_t capacity, size_t* required);

/**
 * @brief 用可 round-trip 的 C locale 文本格式化 double。
 * @param value: 输入值。
 * @param buffer: 输出缓冲区；capacity 为 0 时可以为 NULL。
 * @param capacity: 缓冲区总容量。
 * @param required: 接收不含结尾 NUL 的所需字节数。
 * @return 缓冲区足够时返回 0；不足或参数无效返回 -1 并设置 errno。
 */
C_API int c_ascii_from_double (double value, char* buffer, size_t capacity, size_t* required);

C_END_EXTERN_C

#endif
