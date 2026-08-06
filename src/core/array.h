#ifndef CLIB_ARRAY_H
#define CLIB_ARRAY_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CArray CArray;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建固定元素大小的动态数组。
 * @param elementSize: 每个元素的非零字节数。
 * @param destroy: 删除元素时调用的可选析构回调。
 * @return 新数组；失败时返回 NULL 并设置 errno。
 */
C_API CArray* c_array_new (size_t elementSize, CDestroyNotify destroy);
C_API CArray* c_array_new_full (bool zeroTerminated, size_t elementSize, CDestroyNotify destroy);
C_API bool    c_array_is_zero_terminated (const CArray* array);

/**
 * @brief 创建具有初始容量的动态数组。
 * @param elementSize: 每个元素的非零字节数。
 * @param capacity: 初始元素容量。
 * @param destroy: 可选元素析构回调。
 * @return 新数组；失败时返回 NULL 并设置 errno。
 */
C_API CArray* c_array_new_capacity (size_t elementSize, size_t capacity, CDestroyNotify destroy);

/**
 * @brief 接管 libc 兼容元素缓冲区。
 * @param data: 需要接管的缓冲区；size 为 0 时可以为 NULL。
 * @param size: 元素数量。
 * @param elementSize: 每个元素的非零字节数。
 * @param destroy: 可选元素析构回调。
 * @return 新数组；失败返回 NULL 且不接管 data。
 */
C_API CArray* c_array_new_take (void* data, size_t size, size_t elementSize, CDestroyNotify destroy);

/**
 * @brief 释放数组和剩余元素。
 * @param array: 数组，可以为 NULL。
 */
C_API void    c_array_free (CArray* array);
C_API CArray* c_array_ref (CArray* array);
C_API void    c_array_unref (CArray* array);

/**
 * @brief 获取元素数。
 * @param array: 有效数组。
 * @return 元素数量。
 */
C_API size_t c_array_size (const CArray* array);

/**
 * @brief 获取元素字节数。
 * @param array: 有效数组。
 * @return 每个元素的字节数。
 */
C_API size_t c_array_element_size (const CArray* array);

/**
 * @brief 获取只读元素缓冲区。
 * @param array: 有效数组。
 * @return 借用缓冲区；空数组可以为 NULL。
 */
C_API const void* c_array_data (const CArray* array);

/**
 * @brief 获取可写元素缓冲区。
 * @param array: 有效数组。
 * @return 借用缓冲区；结构修改后可能失效。
 */
C_API void* c_array_data_mutable (CArray* array);

/**
 * @brief 获取只读元素。
 * @param array: 有效数组。
 * @param index: 元素索引。
 * @return 借用元素地址；越界返回 NULL。
 */
C_API const void* c_array_get (const CArray* array, size_t index);

/**
 * @brief 获取可写元素。
 * @param array: 有效数组。
 * @param index: 元素索引。
 * @return 借用元素地址；越界返回 NULL。
 */
C_API void* c_array_get_mutable (CArray* array, size_t index);

/**
 * @brief 确保元素容量。
 * @param array: 有效数组。
 * @param capacity: 最小容量。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_array_reserve (CArray* array, size_t capacity);

/**
 * @brief 调整元素数。
 * @param array: 有效数组。
 * @param size: 新元素数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_array_resize (CArray* array, size_t size);

/**
 * @brief 追加元素。
 * @param array: 有效数组。
 * @param elements: 来源元素。
 * @param count: 元素数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_array_append (CArray* array, const void* elements, size_t count);

/**
 * @brief 前置元素。
 * @param array: 有效数组。
 * @param elements: 来源元素。
 * @param count: 元素数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_array_prepend (CArray* array, const void* elements, size_t count);

/**
 * @brief 在指定位置插入元素。
 * @param array: 有效数组。
 * @param index: 插入索引，可以等于当前 size。
 * @param elements: 来源元素；count 为 0 时可以为 NULL。
 * @param count: 元素数。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 支持 elements 指向 array 自身；失败时数组保持不变。
 */
C_API int c_array_insert (CArray* array, size_t index, const void* elements, size_t count);

/**
 * @brief 稳定删除元素。
 * @param array: 有效数组。
 * @param index: 元素索引。
 * @return 成功返回 0，越界返回 -1。
 */
C_API int c_array_remove (CArray* array, size_t index);

/**
 * @brief 快速删除元素。
 * @param array: 有效数组。
 * @param index: 元素索引。
 * @return 成功返回 0，越界返回 -1。
 */
C_API int c_array_remove_fast (CArray* array, size_t index);

/**
 * @brief 删除元素范围。
 * @param array: 有效数组。
 * @param index: 起始索引。
 * @param count: 删除数。
 * @return 成功返回 0，越界返回 -1。
 */
C_API int c_array_remove_range (CArray* array, size_t index, size_t count);

/**
 * @brief 清空数组并析构全部元素。
 * @param array: 有效数组。
 */
C_API void c_array_clear (CArray* array);

/**
 * @brief 复制数组。
 * @param array: 来源数组。
 * @param copy: 可选深复制回调；来源有析构器时不可为 NULL。
 * @param userData: 传给 copy 的调用方数据。
 * @param destroy: 目标元素析构器；copy 为 NULL 时必须为 NULL。
 * @return 新数组；失败返回 NULL 并回收已复制元素。
 */
C_API CArray* c_array_copy (const CArray* array, CElementCopyFunc copy, void* userData, CDestroyNotify destroy);

/**
 * @brief 消费数组并转移原始缓冲区。
 * @param array: 有效数组。
 * @param data: 接收 libc 兼容缓冲区的位置。
 * @param size: 接收元素数的位置。
 * @return 成功返回 0；参数无效返回 -1。
 * @note 不执行元素析构；使用 c_free() 或 free() 释放 *data。
 */
C_API int  c_array_to_data (CArray* array, void** data, size_t* size);
C_API int  c_array_sort (CArray* array, CCompareFunc compare);
C_API bool c_array_binary_search (const CArray* array, const void* target, CCompareFunc compare, size_t* index);
C_API void c_array_foreach (CArray* array, CVisitFunc visit, void* userData);

C_END_EXTERN_C

#endif
