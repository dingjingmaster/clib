#ifndef CLIB_BIT_LOCK_H
#define CLIB_BIT_LOCK_H

#include <clib/atomic.h>
#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/** 获取位锁；参数无效时忽略操作。 */
C_API void c_bit_lock (CAtomicUint* address, uint32_t lockBit);
/** 尝试获取位锁；参数无效时返回 false。 */
C_API bool c_bit_try_lock (CAtomicUint* address, uint32_t lockBit);
/** 释放位锁；参数无效时忽略操作。 */
C_API void c_bit_unlock (CAtomicUint* address, uint32_t lockBit);

C_END_EXTERN_C

#endif
