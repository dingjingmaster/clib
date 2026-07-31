#ifndef CLIB_CHECKED_MATH_H
#define CLIB_CHECKED_MATH_H

#include <clib/macro.h>

#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 对两个 32 位无符号整数执行溢出检查加法。
 * @param left: 左操作数。
 * @param right: 右操作数。
 * @param result: 成功时接收计算结果，不可为 NULL。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 失败时不修改 result 指向的值。
 */
C_API int c_uint32_add_checked (uint32_t left, uint32_t right, uint32_t* result);

/**
 * @brief 对两个 32 位无符号整数执行溢出检查乘法。
 * @param left: 左操作数。
 * @param right: 右操作数。
 * @param result: 成功时接收计算结果，不可为 NULL。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 失败时不修改 result 指向的值。
 */
C_API int c_uint32_multiply_checked (uint32_t left, uint32_t right, uint32_t* result);

/**
 * @brief 对两个 64 位无符号整数执行溢出检查加法。
 * @param left: 左操作数。
 * @param right: 右操作数。
 * @param result: 成功时接收计算结果，不可为 NULL。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 失败时不修改 result 指向的值。
 */
C_API int c_uint64_add_checked (uint64_t left, uint64_t right, uint64_t* result);

/**
 * @brief 对两个 64 位无符号整数执行溢出检查乘法。
 * @param left: 左操作数。
 * @param right: 右操作数。
 * @param result: 成功时接收计算结果，不可为 NULL。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 失败时不修改 result 指向的值。
 */
C_API int c_uint64_multiply_checked (uint64_t left, uint64_t right, uint64_t* result);

/**
 * @brief 对两个 size_t 值执行溢出检查加法。
 * @param left: 左操作数。
 * @param right: 右操作数。
 * @param result: 成功时接收计算结果，不可为 NULL。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 失败时不修改 result 指向的值。
 */
C_API int c_size_add_checked (size_t left, size_t right, size_t* result);

/**
 * @brief 对两个 size_t 值执行溢出检查乘法。
 * @param left: 左操作数。
 * @param right: 右操作数。
 * @param result: 成功时接收计算结果，不可为 NULL。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 失败时不修改 result 指向的值。
 */
C_API int c_size_multiply_checked (size_t left, size_t right, size_t* result);

C_END_EXTERN_C

#endif
