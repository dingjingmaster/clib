#ifndef CLIB_SPIN_LOCK_H
#define CLIB_SPIN_LOCK_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef uint32_t CSpinLock;

/**
 * @brief 初始化未持有的自旋锁。
 * @param lock: 锁存储；初始化期间不得被其他线程访问。
 */
C_API void c_spin_lock_init (CSpinLock* lock);

/**
 * @brief 获取自旋锁。
 * @param lock: 已初始化的锁。
 */
C_API void c_spin_lock_lock (CSpinLock* lock);

/**
 * @brief 尝试获取自旋锁。
 * @param lock: 已初始化的锁。
 * @return 成功获取返回 true；已被持有返回 false。
 */
C_API bool c_spin_lock_try_lock (CSpinLock* lock);

/**
 * @brief 释放自旋锁。
 * @param lock: 当前线程持有的锁。
 */
C_API void c_spin_lock_unlock (CSpinLock* lock);

C_END_EXTERN_C

#endif
