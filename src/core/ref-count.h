#ifndef CLIB_REF_COUNT_H
#define CLIB_REF_COUNT_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef uint32_t CRefCount;
typedef uint32_t CAtomicRefCount;

/**
 * @brief 将普通引用计数初始化为 1。
 * @param refCount: 需要初始化的引用计数，不可为 NULL。
 */
C_API void c_ref_count_init (CRefCount* refCount);

/**
 * @brief 增加普通引用计数。
 * @param refCount: 有效的普通引用计数，不可为 NULL。
 * @note 计数达到 UINT32_MAX 后保持饱和；普通引用计数不保证线程安全。
 */
C_API void c_ref_count_inc (CRefCount* refCount);

/**
 * @brief 减少普通引用计数。
 * @param refCount: 有效且非零的普通引用计数，不可为 NULL。
 * @return 释放最后一个引用时返回 true，否则返回 false。
 * @note 饱和计数不会减少；普通引用计数不保证线程安全。
 */
C_API bool c_ref_count_dec (CRefCount* refCount);

/**
 * @brief 比较普通引用计数与指定值。
 * @param refCount: 有效的普通引用计数，不可为 NULL。
 * @param value: 需要比较的计数值。
 * @return 两者相等时返回 true，否则返回 false。
 */
C_API bool c_ref_count_compare (const CRefCount* refCount, uint32_t value);

/**
 * @brief 将原子引用计数初始化为 1。
 * @param refCount: 需要初始化的引用计数，不可为 NULL。
 * @note 初始化期间不得有其他线程访问该存储。
 */
C_API void c_atomic_ref_count_init (CAtomicRefCount* refCount);

/**
 * @brief 以原子方式增加引用计数。
 * @param refCount: 有效的原子引用计数，不可为 NULL。
 * @note 计数达到 UINT32_MAX 后保持饱和。
 */
C_API void c_atomic_ref_count_inc (CAtomicRefCount* refCount);

/**
 * @brief 以原子方式减少引用计数。
 * @param refCount: 有效且非零的原子引用计数，不可为 NULL。
 * @return 释放最后一个引用时返回 true，否则返回 false。
 * @note 饱和计数不会减少。
 */
C_API bool c_atomic_ref_count_dec (CAtomicRefCount* refCount);

/**
 * @brief 以原子方式读取并比较引用计数。
 * @param refCount: 有效的原子引用计数，不可为 NULL。
 * @param value: 需要比较的计数值。
 * @return 两者相等时返回 true，否则返回 false。
 */
C_API bool c_atomic_ref_count_compare (const CAtomicRefCount* refCount, uint32_t value);

C_END_EXTERN_C

#endif
