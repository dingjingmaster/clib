#ifndef CLIB_STRING_UTIL_H
#define CLIB_STRING_UTIL_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 复制 NUL 终止字符串。
 * @param text: 来源字符串。
 * @return 拥有型副本；失败时返回 NULL 并设置 errno。
 * @note 使用 c_free() 或 free() 释放返回值。
 */
C_API char* c_strdup (const char* text);

/**
 * @brief 最多复制指定字节的字符串。
 * @param text: 来源字符串。
 * @param maxLength: 最大正文长度。
 * @return 拥有型副本；失败时返回 NULL 并设置 errno。
 * @note 使用 c_free() 或 free() 释放返回值。
 */
C_API char* c_strndup (const char* text, size_t maxLength);
C_API char* c_strnfill (size_t length, char fillChar);
C_API char* c_stpcpy (char* destination, const char* source);
C_API size_t      c_strlcpy (char* destination, const char* source, size_t size);
C_API size_t      c_strlcat (char* destination, const char* source, size_t size);
C_API const char* c_strstr_len (const char* haystack, int64_t haystackLength, const char* needle);
C_API const char* c_strrstr (const char* haystack, const char* needle);
C_API char*       c_strreverse (char* text);

/**
 * @brief 计算字符串哈希。
 * @param text: 指向有效 NUL 终止字符串的指针。
 * @return 基于全部正文的哈希码。
 * @note 参数使用 const void*，因此可直接作为 CHashFunc 使用。
 */
C_API size_t c_str_hash (const void* text);

/**
 * @brief 判断字符串值是否相同。
 * @param left: 指向有效 NUL 终止字符串的左值指针。
 * @param right: 指向有效 NUL 终止字符串的右值指针。
 * @return 相同返回 true，否则返回 false。
 * @note 参数使用 const void*，因此可直接作为 CEqualFunc 使用。
 */
C_API bool c_str_equal (const void* left, const void* right);
C_API bool c_str_has_prefix (const char* text, const char* prefix);
C_API bool c_str_has_suffix (const char* text, const char* suffix);
C_API bool c_str_is_ascii (const char* text);
C_API int  c_ascii_strcasecmp (const char* left, const char* right);
C_API int  c_ascii_strncasecmp (const char* left, const char* right, size_t size);

/**
 * @brief 按无符号字节比较字符串。
 * @param left: 左值。
 * @param right: 右值。
 * @return left 小于、等于或大于 right 时分别返回负数、0 或正数。
 */
C_API int c_str_compare (const char* left, const char* right);

/**
 * @brief 按非空分隔符拆分字符串。
 * @param text: 来源字符串。
 * @param delimiter: 非空分隔字符串。
 * @param maxParts: 最大结果数；0 表示不限制。
 * @param count: 接收结果数的位置。
 * @return NUL 终止的拥有型字符串向量；失败返回 NULL。
 * @note 使用 c_strv_free() 释放，连续或边界分隔符产生空字段。
 */
C_API char** c_str_split (const char* text, const char* delimiter, size_t maxParts, size_t* count);
C_API char** c_str_split_set (const char* text, const char* delimiters, size_t maxParts, size_t* count);
C_API char*  c_str_strip (const char* text, const char* delimiters);
C_API char*  c_str_chug (const char* text, const char* delimiters);
C_API char*  c_str_chomp (const char* text, const char* delimiters);
C_API char*  c_str_ascii_down (const char* text);
C_API char*  c_str_ascii_up (const char* text);
C_API int    c_str_parse_int64 (const char* text, int base, int64_t* value);
C_API int    c_str_parse_uint64 (const char* text, int base, uint64_t* value);
C_API char*  c_str_escape (const char* text, bool quote);

/**
 * @brief 连接字符串数组。
 * @param separator: 元素间分隔字符串。
 * @param values: 包含 count 个非 NULL 字符串的数组；count 为 0 时可为 NULL。
 * @param count: 元素数。
 * @return 拥有型结果；失败返回 NULL。
 * @note 使用 c_free() 或 free() 释放返回值。
 */
C_API char* c_str_join (const char* separator, const char* const* values, size_t count);
C_API char* c_strjoinv (const char* separator, const char* const* values);
C_API char* c_strconcat (const char* first, ...);

/**
 * @brief 释放字符串向量。
 * @param values: 向量，可以为 NULL。
 * @param count: 元素数。
 */
C_API void c_strv_free (char** values, size_t count);
C_API void   c_strfreev (char** values);
C_API size_t c_strv_length (const char* const* values);
C_API bool   c_strv_contains (const char* const* values, const char* text);
C_API bool   c_strv_equal (const char* const* left, const char* const* right);
C_API char** c_strdupv (const char* const* values);

/**
 * @brief 深复制字符串数组。
 * @param values: 包含 count 个非 NULL 字符串的数组。
 * @param count: 元素数。
 * @return NUL 终止的拥有型副本；失败返回 NULL。
 * @note 使用 c_strv_free() 释放返回值。
 */
C_API char** c_strv_copy (const char* const* values, size_t count);

C_END_EXTERN_C

#endif
