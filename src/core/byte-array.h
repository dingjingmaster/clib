#ifndef CLIB_BYTE_ARRAY_H
#define CLIB_BYTE_ARRAY_H

#include <clib/bytes.h>
#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CByteArray CByteArray;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建空字节数组。
 * @return 新数组；失败时返回 NULL 并设置 errno。
 */
C_API CByteArray* c_byte_array_new (void);

/**
 * @brief 创建具有初始容量的字节数组。
 * @param capacity: 初始字节容量。
 * @return 新数组；失败时返回 NULL 并设置 errno。
 */
C_API CByteArray* c_byte_array_new_capacity (size_t capacity);

/**
 * @brief 接管 libc 兼容字节缓冲区。
 * @param data: 需要接管的缓冲区；size 为 0 时可以为 NULL。
 * @param size: 有效字节数。
 * @return 新数组；失败时返回 NULL 且不接管 data。
 */
C_API CByteArray* c_byte_array_new_take (unsigned char* data, size_t size);

/**
 * @brief 释放字节数组。
 * @param array: 数组，可以为 NULL。
 */
C_API void        c_byte_array_free (CByteArray* array);
C_API CByteArray* c_byte_array_ref (CByteArray* array);
C_API void        c_byte_array_unref (CByteArray* array);

/**
 * @brief 复制字节数组。
 * @param array: 来源数组。
 * @return 独立副本；失败时返回 NULL。
 */
C_API CByteArray* c_byte_array_copy (const CByteArray* array);

/**
 * @brief 获取有效字节数。
 * @param array: 有效数组。
 * @return 有效字节数。
 */
C_API size_t c_byte_array_size (const CByteArray* array);

/**
 * @brief 获取当前字节容量。
 * @param array: 有效数组。
 * @return 当前容量。
 */
C_API size_t c_byte_array_capacity (const CByteArray* array);

/**
 * @brief 获取只读字节缓冲区。
 * @param array: 有效数组。
 * @return 借用缓冲区；空数组可以为 NULL。
 */
C_API const unsigned char* c_byte_array_data (const CByteArray* array);

/**
 * @brief 获取可写字节缓冲区。
 * @param array: 有效数组。
 * @return 借用缓冲区；结构修改后可能失效。
 */
C_API unsigned char* c_byte_array_data_mutable (CByteArray* array);

/**
 * @brief 获取只读字节。
 * @param array: 有效数组。
 * @param index: 字节索引。
 * @return 借用字节地址；越界返回 NULL。
 */
C_API const unsigned char* c_byte_array_get (const CByteArray* array, size_t index);
C_API bool                 c_byte_array_find (const CByteArray* array, const void* needle, size_t size, size_t* index);

/**
 * @brief 确保字节容量。
 * @param array: 有效数组。
 * @param capacity: 最小容量。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_byte_array_reserve (CByteArray* array, size_t capacity);

/**
 * @brief 调整有效字节数。
 * @param array: 有效数组。
 * @param size: 新字节数。
 * @return 成功返回 0，失败返回 -1。
 * @note 增长区域全部清零。
 */
C_API int c_byte_array_resize (CByteArray* array, size_t size);

/**
 * @brief 追加字节。
 * @param array: 有效数组。
 * @param data: 来源字节；size 为 0 时可以为 NULL。
 * @param size: 来源字节数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_byte_array_append (CByteArray* array, const void* data, size_t size);
C_API int c_byte_array_extend (CByteArray* array, const void* data, size_t size);

/**
 * @brief 前置字节。
 * @param array: 有效数组。
 * @param data: 来源字节；size 为 0 时可以为 NULL。
 * @param size: 来源字节数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_byte_array_prepend (CByteArray* array, const void* data, size_t size);

/**
 * @brief 在指定位置插入字节。
 * @param array: 有效数组。
 * @param index: 插入索引，可以等于当前 size。
 * @param data: 来源字节；size 为 0 时可以为 NULL。
 * @param size: 来源字节数。
 * @return 成功返回 0，失败返回 -1。
 * @note 支持 data 指向 array 自身；失败时数组保持不变。
 */
C_API int c_byte_array_insert (CByteArray* array, size_t index, const void* data, size_t size);

/**
 * @brief 稳定删除一个字节。
 * @param array: 有效数组。
 * @param index: 字节索引。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_byte_array_remove (CByteArray* array, size_t index);

/**
 * @brief 快速删除一个字节。
 * @param array: 有效数组。
 * @param index: 字节索引。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_byte_array_remove_fast (CByteArray* array, size_t index);

/**
 * @brief 删除字节范围。
 * @param array: 有效数组。
 * @param index: 起始索引。
 * @param size: 删除字节数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_byte_array_remove_range (CByteArray* array, size_t index, size_t size);

/**
 * @brief 清空字节数组。
 * @param array: 有效数组。
 */
C_API void c_byte_array_clear (CByteArray* array);

/**
 * @brief 消费数组并转移字节缓冲区。
 * @param array: 有效数组。
 * @param data: 接收 libc 兼容缓冲区的位置。
 * @param size: 接收有效字节数的位置。
 * @return 成功返回 0，失败返回 -1。
 * @note 使用 c_free() 或 free() 释放 *data。
 */
C_API int c_byte_array_to_data (CByteArray* array, unsigned char** data, size_t* size);
C_API int c_byte_array_steal (CByteArray* array, unsigned char** data, size_t* size);

/**
 * @brief 消费数组并创建不可变共享字节对象。
 * @param array: 有效数组。
 * @return 零拷贝接管缓冲区的 CBytes；失败时返回 NULL 且 array 仍有效。
 * @note 返回对象使用 c_bytes_unref() 释放。
 */
C_API CBytes* c_byte_array_to_bytes (CByteArray* array);

C_END_EXTERN_C

#endif
