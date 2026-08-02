#ifndef CLIB_ATOMIC_H
#define CLIB_ATOMIC_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/** 顺序一致的有符号 32 位原子值。 */
typedef volatile uint32_t CAtomicInt;
/** 顺序一致的无符号 32 位原子值。 */
typedef volatile uint32_t CAtomicUint;

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CAtomicPointer CAtomicPointer;
/* NOLINTEND(bugprone-reserved-identifier) */

struct _CAtomicPointer
{
    void* volatile value;
};

/** 初始化原子整数。 */
C_API void c_atomic_int_init (CAtomicInt* atomic, int32_t value);
/** 读取原子整数。 */
C_API int32_t c_atomic_int_get (const CAtomicInt* atomic);
/** 写入原子整数。 */
C_API void c_atomic_int_set (CAtomicInt* atomic, int32_t value);
/** 将原子整数加一。 */
C_API void c_atomic_int_inc (CAtomicInt* atomic);
/** 将原子整数减一，并返回结果是否为零。 */
C_API bool c_atomic_int_dec_and_test (CAtomicInt* atomic);
/** 值匹配时将 oldValue 替换为 newValue。 */
C_API bool c_atomic_int_compare_exchange (CAtomicInt* atomic, int32_t oldValue, int32_t newValue);
/** 交换原子整数并返回旧值。 */
C_API int32_t c_atomic_int_exchange (CAtomicInt* atomic, int32_t newValue);
/** 加上 value 并返回旧值。 */
C_API int32_t c_atomic_int_add (CAtomicInt* atomic, int32_t value);
/** 执行按位与并返回旧值。 */
C_API uint32_t c_atomic_uint_and (CAtomicUint* atomic, uint32_t value);
/** 执行按位或并返回旧值。 */
C_API uint32_t c_atomic_uint_or (CAtomicUint* atomic, uint32_t value);
/** 执行按位异或并返回旧值。 */
C_API uint32_t c_atomic_uint_xor (CAtomicUint* atomic, uint32_t value);

/** 初始化原子指针值。 */
C_API void c_atomic_pointer_init (CAtomicPointer* atomic, void* value);
/** 读取原子指针值。 */
C_API void* c_atomic_pointer_get (const CAtomicPointer* atomic);
/** 写入原子指针值。 */
C_API void c_atomic_pointer_set (CAtomicPointer* atomic, void* value);
/** 指针匹配时将 oldValue 替换为 newValue。 */
C_API bool c_atomic_pointer_compare_exchange (CAtomicPointer* atomic, void* oldValue, void* newValue);
/** 交换原子指针并返回旧值。 */
C_API void* c_atomic_pointer_exchange (CAtomicPointer* atomic, void* newValue);

C_END_EXTERN_C

#endif
