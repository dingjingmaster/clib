#ifndef CLIB_TYPES_H
#define CLIB_TYPES_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 销毁调用方关联数据的回调函数。
 * @param data: 需要销毁的数据，是否可为 NULL 由保存该回调的 API 约定。
 */
typedef void (*CDestroyNotify) (void* data);

/**
 * @brief 比较两个值的回调函数。
 * @param left: 左侧值。
 * @param right: 右侧值。
 * @return left 小于、等于或大于 right 时分别返回负数、0 或正数。
 */
typedef int (*CCompareFunc) (const void* left, const void* right);

/**
 * @brief 判断两个值是否相等的回调函数。
 * @param left: 左侧值。
 * @param right: 右侧值。
 * @return 两个值相等时返回 true，否则返回 false。
 */
typedef bool (*CEqualFunc) (const void* left, const void* right);

/**
 * @brief 计算值的哈希码。
 * @param value: 需要计算哈希码的值。
 * @return value 对应的哈希码。
 */
typedef size_t (*CHashFunc) (const void* value);

C_END_EXTERN_C

#endif
