#ifndef CLIB_ALGORITHM_H
#define CLIB_ALGORITHM_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 对连续数组执行就地排序。
 * @param base: 数组首地址；count 为 0 时可以为 NULL。
 * @param count: 元素数量。
 * @param elementSize: 单个元素字节数，必须大于 0。
 * @param compare: 元素比较器，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 * @note 排序稳定性由 libc 的 qsort() 实现决定。
 */
C_API int c_sort (void* base, size_t count, size_t elementSize, CCompareFunc compare);

/**
 * @brief 在已排序的连续数组中执行二分查找。
 * @param base: 已按 compare 排序的数组；count 为 0 时可以为 NULL。
 * @param count: 元素数量。
 * @param elementSize: 单个元素字节数，必须大于 0。
 * @param key: 待查找键，不可为 NULL。
 * @param compare: 与数组元素和 key 比较的比较器，不可为 NULL。
 * @param index: 找到时接收元素下标，不可为 NULL；未找到时保持不变。
 * @return 找到返回 true；未找到返回 false；参数无效或字节偏移溢出返回 false 并设置 errno。
 */
C_API bool c_binary_search (const void* base, size_t count, size_t elementSize, const void* key, CCompareFunc compare,
                            size_t* index);

C_END_EXTERN_C

#endif
