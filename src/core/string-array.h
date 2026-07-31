#ifndef CLIB_STRING_ARRAY_H
#define CLIB_STRING_ARRAY_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CStringArray CStringArray;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建空的拥有型字符串数组。
 * @return 新数组；失败时返回 NULL 并设置 errno。
 * @note 使用 c_string_array_free() 释放返回值。
 */
C_API CStringArray* c_string_array_new (void);

/**
 * @brief 释放字符串数组及其全部元素。
 * @param array: 数组，可以为 NULL。
 */
C_API void c_string_array_free (CStringArray* array);

/**
 * @brief 获取数组元素数。
 * @param array: 有效数组。
 * @return 元素数；参数无效时返回 0 并设置 errno。
 */
C_API size_t c_string_array_size (const CStringArray* array);

/**
 * @brief 获取指定元素。
 * @param array: 有效数组。
 * @param index: 元素索引。
 * @return 借用字符串；越界时返回 NULL 并设置 errno。
 */
C_API const char* c_string_array_get (const CStringArray* array, size_t index);

/**
 * @brief 确保数组至少具有指定元素容量。
 * @param array: 有效数组。
 * @param capacity: 最小元素容量。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 失败时数组保持不变。
 */
C_API int c_string_array_reserve (CStringArray* array, size_t capacity);

/**
 * @brief 复制并追加字符串。
 * @param array: 有效数组。
 * @param value: 来源字符串。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 */
C_API int c_string_array_append (CStringArray* array, const char* value);

/**
 * @brief 接管并追加 libc 兼容字符串。
 * @param array: 有效数组。
 * @param value: 需要接管的字符串。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 仅成功时接管 value。
 */
C_API int c_string_array_append_take (CStringArray* array, char* value);

/**
 * @brief 原子地复制并追加多个字符串。
 * @param array: 有效数组。
 * @param values: 包含 count 个非 NULL 字符串的数组。
 * @param count: 追加数量。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 失败时不追加任何元素。
 */
C_API int c_string_array_append_many (CStringArray* array, const char* const* values, size_t count);

/**
 * @brief 清空数组但保留元素容量。
 * @param array: 有效数组。
 */
C_API void c_string_array_clear (CStringArray* array);

/**
 * @brief 深复制字符串数组。
 * @param array: 有效数组。
 * @return 新数组；失败返回 NULL 并设置 errno。
 */
C_API CStringArray* c_string_array_copy (const CStringArray* array);

/**
 * @brief 消费数组并导出 NUL 终止字符串向量。
 * @param array: 有效数组。
 * @param values: 接收拥有型向量的位置。
 * @param count: 接收元素数的位置。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 * @note 仅成功时消费 array；使用 c_strv_free() 释放 *values。
 */
C_API int c_string_array_to_strv (CStringArray* array, char*** values, size_t* count);

/**
 * @brief 使用分隔符连接数组元素。
 * @param array: 有效数组。
 * @param separator: 元素间分隔字符串。
 * @return 拥有型字符串；失败返回 NULL 并设置 errno。
 * @note 使用 c_free() 或 free() 释放返回值。
 */
C_API char* c_string_array_join (const CStringArray* array, const char* separator);

C_END_EXTERN_C

#endif
