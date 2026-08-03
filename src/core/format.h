#ifndef CLIB_FORMAT_H
#define CLIB_FORMAT_H

#include <clib/macro.h>
#include <clib/string.h>

#include <stdarg.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 使用 va_list 分配格式化字符串。
 * @param format: printf 风格格式字符串。
 * @param args: 格式参数列表。
 * @return 拥有型字符串；失败时返回 NULL 并设置 errno。
 * @note 不遍历 args 本身；返回值使用 c_free() 或 free() 释放。
 */
C_API char* c_strdup_vprintf (const char* format, va_list args) C_PRINTF (1, 0);

/**
 * @brief 分配 printf 风格格式化字符串。
 * @param format: printf 风格格式字符串。
 * @return 拥有型字符串；失败时返回 NULL 并设置 errno。
 * @note 使用 c_free() 或 free() 释放返回值。
 */
C_API char* c_strdup_printf (const char* format, ...) C_PRINTF (1, 2);

/**
 * @brief 使用 va_list 替换动态字符串内容。
 * @param string: 有效动态字符串。
 * @param format: printf 风格格式字符串。
 * @param args: 格式参数列表。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 失败时 string 保持原内容。
 */
C_API int c_string_vprintf (CString* string, const char* format, va_list args) C_PRINTF (2, 0);

/**
 * @brief 使用格式化结果替换动态字符串内容。
 * @param string: 有效动态字符串。
 * @param format: printf 风格格式字符串。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 */
C_API int c_string_printf (CString* string, const char* format, ...) C_PRINTF (2, 3);

/**
 * @brief 使用 va_list 追加格式化结果。
 * @param string: 有效动态字符串。
 * @param format: printf 风格格式字符串。
 * @param args: 格式参数列表。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 失败时 string 保持原内容。
 */
C_API int c_string_append_vprintf (CString* string, const char* format, va_list args) C_PRINTF (2, 0);

/**
 * @brief 追加格式化结果。
 * @param string: 有效动态字符串。
 * @param format: printf 风格格式字符串。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 */
C_API int c_string_append_printf (CString* string, const char* format, ...) C_PRINTF (2, 3);

/** @brief 将字节数格式化为十进制 SI 人类可读文本，结果使用 c_free() 释放。 */
C_API char* c_format_size (uint64_t size);

enum
{
    C_FORMAT_SIZE_LONG_FORMAT = 1u << 0,
    C_FORMAT_SIZE_IEC_UNITS = 1u << 1,
    C_FORMAT_SIZE_BITS = 1u << 2,
    C_FORMAT_SIZE_ONLY_VALUE = 1u << 3,
    C_FORMAT_SIZE_ONLY_UNIT = 1u << 4
};

/** @brief 按 flags 格式化字节/位大小；结果使用 c_free() 释放。 */
C_API char* c_format_size_full (uint64_t size, unsigned int flags);

/** @brief 使用旧式 1024 进制 KB 后缀格式化大小，结果使用 c_free() 释放。 */
C_API char* c_format_size_for_display (uint64_t size);

/** @brief 有界 va_list 格式化；返回不含结尾 NUL 的所需长度。 */
C_API int c_vsnprintf (char* buffer, size_t capacity, const char* format, va_list args) C_PRINTF (3, 0);

/** @brief 有界格式化；返回不含结尾 NUL 的所需长度。 */
C_API int c_snprintf (char* buffer, size_t capacity, const char* format, ...) C_PRINTF (3, 4);

C_END_EXTERN_C

#endif
