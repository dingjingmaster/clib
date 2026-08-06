#ifndef CLIB_RANDOM_H
#define CLIB_RANDOM_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CRandom CRandom;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建使用指定 seed 的可复现伪随机生成器。
 * @param seed: 初始种子；相同种子产生相同序列。
 * @return 成功时返回新生成器；内存不足时返回 NULL 并设置 errno。
 * @note 该生成器不提供密码学安全性；不要用于密钥、令牌或安全 nonce。
 */
C_API CRandom* c_random_new (uint64_t seed);

/**
 * @brief 使用操作系统熵源创建不可复现的伪随机生成器。
 * @return 成功时返回新生成器；熵源或内存失败时返回 NULL 并设置 errno。
 * @note 熵源只用于初始化可预测的 CRandom 状态；生成器本身仍不提供密码学安全性。
 */
C_API CRandom* c_random_new_system_seeded (void);

/**
 * @brief 创建自动播种的非安全伪随机生成器。
 * @return 成功时返回新生成器；内存不足时返回 NULL 并设置 errno。
 * @note 优先使用系统熵源；熵源失败时回退到时间/进程扰动。生成器本身仍不提供密码学安全性。
 */
C_API CRandom* c_random_new_auto_seeded (void);

/**
 * @brief 使用 32 位 seed 数组创建可复现伪随机生成器。
 * @param seeds: seed 数组；count 非 0 时不可为 NULL。
 * @param count: seed 数量；0 表示使用固定默认 seed。
 * @return 成功时返回新生成器；参数无效或内存不足时返回 NULL 并设置 errno。
 */
C_API CRandom* c_random_new_seed_array (const uint32_t* seeds, size_t count);

/**
 * @brief 复制伪随机生成器的当前状态。
 * @param random: 有效生成器，不可为 NULL。
 * @return 成功时返回状态相同的新生成器；参数无效或内存不足时返回 NULL 并设置 errno。
 */
C_API CRandom* c_random_copy (const CRandom* random);

/**
 * @brief 将伪随机生成器重置到指定 seed 的初始状态。
 * @param random: 有效生成器，不可为 NULL。
 * @param seed: 初始种子；相同种子产生相同序列。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_reset (CRandom* random, uint64_t seed);

/**
 * @brief 将伪随机生成器重置到 32 位 seed 的初始状态。
 * @param random: 有效生成器，不可为 NULL。
 * @param seed: 初始种子；相同种子产生相同序列。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_set_seed (CRandom* random, uint32_t seed);

/**
 * @brief 将伪随机生成器重置到 32 位 seed 数组派生的初始状态。
 * @param random: 有效生成器，不可为 NULL。
 * @param seeds: seed 数组；count 非 0 时不可为 NULL。
 * @param count: seed 数量；0 表示使用固定默认 seed。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_set_seed_array (CRandom* random, const uint32_t* seeds, size_t count);

/**
 * @brief 释放伪随机生成器。
 * @param random: 生成器，可以为 NULL。
 */
C_API void c_random_free (CRandom* random);

/**
 * @brief 生成下一个无符号 32 位值。
 * @param random: 有效生成器，不可为 NULL。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_next_uint32 (CRandom* random, uint32_t* value);

/**
 * @brief 生成下一个无符号 64 位值。
 * @param random: 有效生成器，不可为 NULL。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_next_uint64 (CRandom* random, uint64_t* value);

/**
 * @brief 生成半开区间 [0, 1) 中的双精度值。
 * @param random: 有效生成器，不可为 NULL。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_next_double (CRandom* random, double* value);

/**
 * @brief 生成下一个布尔值。
 * @param random: 有效生成器，不可为 NULL。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_next_boolean (CRandom* random, bool* value);

/**
 * @brief 在半开区间 [begin, end) 中生成无偏无符号 32 位值。
 * @param random: 有效生成器，不可为 NULL。
 * @param begin: 区间下界，包含。
 * @param end: 区间上界，不包含，必须大于 begin。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_int_range (CRandom* random, uint32_t begin, uint32_t end, uint32_t* value);

/**
 * @brief 在半开区间 [begin, end) 中生成有符号 32 位值。
 * @param random: 有效生成器，不可为 NULL。
 * @param begin: 区间下界，包含。
 * @param end: 区间上界，不包含，必须大于 begin。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_int32_range (CRandom* random, int32_t begin, int32_t end, int32_t* value);

/**
 * @brief 在半开区间 [begin, end) 中生成双精度值。
 * @param random: 有效生成器，不可为 NULL。
 * @param begin: 区间下界，包含。
 * @param end: 区间上界，不包含，必须大于 begin。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_random_double_range (CRandom* random, double begin, double end, double* value);

/**
 * @brief 重置进程级全局伪随机生成器 seed。
 * @param seed: 新 seed。
 * @return 成功返回 0；初始化全局锁失败返回 -1 并设置 errno。
 * @note 全局生成器只用于非安全随机便利调用；需要独立可复现序列时使用 CRandom 对象。
 */
C_API int c_random_global_set_seed (uint32_t seed);

/**
 * @brief 从进程级全局伪随机生成器读取 32 位值。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或全局状态初始化失败返回 -1 并设置 errno。
 */
C_API int c_random_global_next_uint32 (uint32_t* value);

/**
 * @brief 从进程级全局伪随机生成器读取 64 位值。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或全局状态初始化失败返回 -1 并设置 errno。
 */
C_API int c_random_global_next_uint64 (uint64_t* value);

/**
 * @brief 从进程级全局伪随机生成器读取布尔值。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或全局状态初始化失败返回 -1 并设置 errno。
 */
C_API int c_random_global_next_boolean (bool* value);

/**
 * @brief 从进程级全局伪随机生成器读取 [0, 1) 双精度值。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或全局状态初始化失败返回 -1 并设置 errno。
 */
C_API int c_random_global_next_double (double* value);

/**
 * @brief 从进程级全局伪随机生成器读取 [begin, end) 无符号 32 位值。
 * @param begin: 区间下界，包含。
 * @param end: 区间上界，不包含，必须大于 begin。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或全局状态初始化失败返回 -1 并设置 errno。
 */
C_API int c_random_global_int_range (uint32_t begin, uint32_t end, uint32_t* value);

/**
 * @brief 从进程级全局伪随机生成器读取 [begin, end) 有符号 32 位值。
 * @param begin: 区间下界，包含。
 * @param end: 区间上界，不包含，必须大于 begin。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或全局状态初始化失败返回 -1 并设置 errno。
 */
C_API int c_random_global_int32_range (int32_t begin, int32_t end, int32_t* value);

/**
 * @brief 从进程级全局伪随机生成器读取 [begin, end) 双精度值。
 * @param begin: 区间下界，包含。
 * @param end: 区间上界，不包含，必须大于 begin。
 * @param value: 接收结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或全局状态初始化失败返回 -1 并设置 errno。
 */
C_API int c_random_global_double_range (double begin, double end, double* value);

/**
 * @brief 从操作系统安全熵源读取字节。
 * @param buffer: 接收缓冲区；size 为 0 时可以为 NULL。
 * @param size: 需要读取的字节数。
 * @return 成功返回 0；参数无效或系统熵源失败返回 -1 并设置 errno。
 * @note 该接口与可预测的 CRandom 独立，可用于密钥、令牌和 nonce 的初始熵。
 */
C_API int c_random_system_bytes (void* buffer, size_t size);

C_END_EXTERN_C

#endif
