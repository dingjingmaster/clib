#ifndef CLIB_BIT_H
#define CLIB_BIT_H

#include <clib/macro.h>

#include <limits.h>

C_BEGIN_EXTERN_C

/** @brief 查找 nthBit 之后的最低置位；不存在返回 -1。 */
C_API int c_bit_nth_lsf (unsigned long mask, int nthBit);

/** @brief 查找 nthBit 之前的最高置位；不存在返回 -1。 */
C_API int c_bit_nth_msf (unsigned long mask, int nthBit);

/** @brief 返回无符号数所需的最小位数，零至少需要 1 位。 */
C_API int c_bit_storage (unsigned long number);

C_END_EXTERN_C

#endif
