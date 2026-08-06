#ifndef CLIB_POINTER_ARRAY_H
#define CLIB_POINTER_ARRAY_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CPointerArray CPointerArray;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建拥有型指针数组。
 * @param destroy: 可选元素析构器。
 * @return 新数组或 NULL。
 */
C_API CPointerArray* c_pointer_array_new (CDestroyNotify destroy);

/**
 * @brief 创建预留容量的指针数组。
 * @param capacity: 初始容量。
 * @param destroy: 可选析构器。
 * @return 新数组或 NULL。
 */
C_API CPointerArray* c_pointer_array_new_capacity (size_t capacity, CDestroyNotify destroy);

/**
 * @brief 接管指针缓冲区。
 * @param data: count 个指针的 libc 缓冲区。
 * @param count: 元素数。
 * @param destroy: 可选析构器。
 * @return 新数组或 NULL；仅成功时接管。
 */
C_API CPointerArray* c_pointer_array_new_take (void** data, size_t count, CDestroyNotify destroy);

/**
 * @brief 释放数组和元素。
 * @param array: 数组，可以为 NULL。
 */
C_API void           c_pointer_array_free (CPointerArray* array);
C_API CPointerArray* c_pointer_array_ref (CPointerArray* array);
C_API void           c_pointer_array_unref (CPointerArray* array);

/**
 * @brief 获取元素数。
 * @param array: 有效数组。
 * @return 元素数。
 */
C_API size_t c_pointer_array_size (const CPointerArray* array);

/**
 * @brief 获取尾部 NULL 的只读指针缓冲区。
 * @param array: 有效数组。
 * @return 借用缓冲区。
 */
C_API void* const* c_pointer_array_data (const CPointerArray* array);

/**
 * @brief 获取元素。
 * @param array: 有效数组。
 * @param index: 索引。
 * @return 元素；越界返回 NULL 并设置 errno。
 */
C_API void* c_pointer_array_get (const CPointerArray* array, size_t index);

/**
 * @brief 确保容量。
 * @param array: 有效数组。
 * @param capacity: 最小容量。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_pointer_array_reserve (CPointerArray* array, size_t capacity);

/**
 * @brief 调整长度，增长元素为 NULL。
 * @param array: 有效数组。
 * @param size: 新长度。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_pointer_array_resize (CPointerArray* array, size_t size);

/**
 * @brief 追加并接管指针。
 * @param array: 有效数组。
 * @param value: 指针，可以为 NULL。
 * @return 成功返回 0，失败不接管。
 */
C_API int c_pointer_array_append (CPointerArray* array, void* value);

/**
 * @brief 插入并接管指针。
 * @param array: 有效数组。
 * @param index: 插入索引。
 * @param value: 指针。
 * @return 成功返回 0，失败不接管。
 */
C_API int c_pointer_array_insert (CPointerArray* array, size_t index, void* value);

/**
 * @brief 深复制追加来源元素。
 * @param array: 目标。
 * @param source: 来源。
 * @param copy: 可选复制回调。
 * @param userData: 回调数据。
 * @return 成功返回 0，失败保持目标不变。
 */
C_API int c_pointer_array_extend (CPointerArray* array, const CPointerArray* source, CCopyFunc copy, void* userData);

/**
 * @brief 转移来源全部元素并消费来源。
 * @param array: 目标。
 * @param source: 来源。
 * @return 成功返回 0，失败不消费来源。
 */
C_API int c_pointer_array_extend_take (CPointerArray* array, CPointerArray* source);

/**
 * @brief 查找相同指针。
 * @param array: 数组。
 * @param value: 查找值。
 * @param index: 可选结果索引。
 * @return 找到返回 true。
 */
C_API bool c_pointer_array_find (const CPointerArray* array, const void* value, size_t* index);

/**
 * @brief 使用相等回调查找。
 * @param array: 数组。
 * @param value: 查找值。
 * @param equal: 相等回调。
 * @param index: 可选结果索引。
 * @return 找到返回 true。
 */
C_API bool c_pointer_array_find_with (const CPointerArray* array, const void* value, CEqualFunc equal, size_t* index);

/**
 * @brief 稳定删除并析构元素。
 * @param array: 数组。
 * @param index: 索引。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_pointer_array_remove (CPointerArray* array, size_t index);

/**
 * @brief 快速删除并析构元素。
 * @param array: 数组。
 * @param index: 索引。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_pointer_array_remove_fast (CPointerArray* array, size_t index);

/**
 * @brief 删除并析构范围。
 * @param array: 数组。
 * @param index: 起始索引。
 * @param count: 数量。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_pointer_array_remove_range (CPointerArray* array, size_t index, size_t count);

/**
 * @brief 稳定移除并转移元素所有权。
 * @param array: 数组。
 * @param index: 索引。
 * @return 元素；失败返回 NULL。
 */
C_API void* c_pointer_array_steal (CPointerArray* array, size_t index);

/**
 * @brief 快速移除并转移元素所有权。
 * @param array: 数组。
 * @param index: 索引。
 * @return 元素；失败返回 NULL。
 */
C_API void* c_pointer_array_steal_fast (CPointerArray* array, size_t index);

/**
 * @brief 清空并析构元素。
 * @param array: 有效数组。
 */
C_API void c_pointer_array_clear (CPointerArray* array);

/**
 * @brief 复制数组。
 * @param array: 来源。
 * @param copy: 可选复制回调。
 * @param userData: 回调数据。
 * @param destroy: 目标析构器。
 * @return 新数组或 NULL。
 */
C_API CPointerArray* c_pointer_array_copy (const CPointerArray* array, CCopyFunc copy, void* userData,
                                           CDestroyNotify destroy);

/**
 * @brief 消费数组并导出尾部 NULL 的缓冲区。
 * @param array: 数组。
 * @param data: 接收缓冲区。
 * @param size: 接收元素数。
 * @return 成功返回 0。
 */
C_API int c_pointer_array_to_data (CPointerArray* array, void*** data, size_t* size);

/**
 * @brief 同步遍历元素。
 * @param array: 数组。
 * @param visit: 回调。
 * @param userData: 回调数据。
 */
C_API void c_pointer_array_visit (CPointerArray* array, CVisitFunc visit, void* userData);
C_API int  c_pointer_array_sort (CPointerArray* array, CCompareFunc compare);
C_API int  c_pointer_array_sort_values (CPointerArray* array, CCompareFunc compare);
C_API void c_pointer_array_foreach (CPointerArray* array, CVisitFunc visit, void* userData);

C_END_EXTERN_C

#endif
