#ifndef CLIB_ONCE_H
#define CLIB_ONCE_H

#include <clib/macro.h>

#include <stdint.h>

C_BEGIN_EXTERN_C

typedef uint32_t COnce;
typedef void (*COnceFunc) (void* userData);

#define C_ONCE_INIT ((COnce)0)

/**
 * @brief 初始化未执行的 once。
 * @param once: once 存储；初始化期间不得被其他线程访问。
 */
C_API void c_once_init (COnce* once);

/**
 * @brief 执行一次初始化回调。
 * @param once: 已初始化或使用 C_ONCE_INIT 初始化的 once。
 * @param func: 非空初始化回调。
 * @param userData: 传递给回调的用户数据。
 * @note 同一个回调递归调用同一个 once 会死锁；回调不得再次初始化该 once。
 */
C_API void c_once_call (COnce* once, COnceFunc func, void* userData);

C_END_EXTERN_C

#endif
