#ifndef CLIB_RC_BOX_H
#define CLIB_RC_BOX_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 分配带普通引用计数的未初始化内存块。
 * @param size: payload 字节数，必须大于 0。
 * @return 成功时返回适当对齐的 payload；失败时返回 NULL 并设置 errno。
 * @note 返回值只能使用 c_rc_box_unref() 或 c_rc_box_unref_full() 释放。
 */
C_API void* c_rc_box_alloc (size_t size);

/**
 * @brief 分配带普通引用计数的零初始化内存块。
 * @param size: payload 字节数，必须大于 0。
 * @return 成功时返回适当对齐的 payload；失败时返回 NULL 并设置 errno。
 * @note 返回值只能使用 c_rc_box_unref() 或 c_rc_box_unref_full() 释放。
 */
C_API void* c_rc_box_alloc_zero (size_t size);

/**
 * @brief 复制数据到新的普通引用计数内存块。
 * @param data: 需要复制的数据，不可为 NULL。
 * @param size: 需要复制的字节数，必须大于 0。
 * @return 成功时返回独立 payload；失败时返回 NULL 并设置 errno。
 */
C_API void* c_rc_box_duplicate (const void* data, size_t size);

/**
 * @brief 增加普通引用计数内存块的引用。
 * @param box: 有效的普通引用计数 payload，不可为 NULL。
 * @return 与 box 相同的 payload 指针。
 * @note 普通引用计数内存块不保证线程安全。
 */
C_API void* c_rc_box_ref (void* box);

/**
 * @brief 释放普通引用计数内存块的一个引用。
 * @param box: 有效的普通引用计数 payload，不可为 NULL。
 */
C_API void c_rc_box_unref (void* box);

/**
 * @brief 释放普通引用计数内存块并在最后一个引用上清理 payload。
 * @param box: 有效的普通引用计数 payload，不可为 NULL。
 * @param destroy: 最后一次释放时调用的清理函数；可以为 NULL。
 * @note destroy 接收 box 且恰好调用一次；回调返回后内存由 clib 释放。
 */
C_API void c_rc_box_unref_full (void* box, CDestroyNotify destroy);

/**
 * @brief 获取普通引用计数内存块的 payload 大小。
 * @param box: 有效的普通引用计数 payload，不可为 NULL。
 * @return 创建 box 时指定的字节数。
 */
C_API size_t c_rc_box_size (const void* box);

/**
 * @brief 分配带原子引用计数的未初始化内存块。
 * @param size: payload 字节数，必须大于 0。
 * @return 成功时返回适当对齐的 payload；失败时返回 NULL 并设置 errno。
 * @note 返回值只能使用 c_atomic_rc_box_unref() 或 c_atomic_rc_box_unref_full() 释放。
 */
C_API void* c_atomic_rc_box_alloc (size_t size);

/**
 * @brief 分配带原子引用计数的零初始化内存块。
 * @param size: payload 字节数，必须大于 0。
 * @return 成功时返回适当对齐的 payload；失败时返回 NULL 并设置 errno。
 * @note 返回值只能使用 c_atomic_rc_box_unref() 或 c_atomic_rc_box_unref_full() 释放。
 */
C_API void* c_atomic_rc_box_alloc_zero (size_t size);

/**
 * @brief 复制数据到新的原子引用计数内存块。
 * @param data: 需要复制的数据，不可为 NULL。
 * @param size: 需要复制的字节数，必须大于 0。
 * @return 成功时返回独立 payload；失败时返回 NULL 并设置 errno。
 */
C_API void* c_atomic_rc_box_duplicate (const void* data, size_t size);

/**
 * @brief 以原子方式增加引用计数内存块的引用。
 * @param box: 有效的原子引用计数 payload，不可为 NULL。
 * @return 与 box 相同的 payload 指针。
 */
C_API void* c_atomic_rc_box_ref (void* box);

/**
 * @brief 以原子方式释放引用计数内存块的一个引用。
 * @param box: 有效的原子引用计数 payload，不可为 NULL。
 */
C_API void c_atomic_rc_box_unref (void* box);

/**
 * @brief 以原子方式释放引用并在最后一个引用上清理 payload。
 * @param box: 有效的原子引用计数 payload，不可为 NULL。
 * @param destroy: 最后一次释放时调用的清理函数；可以为 NULL。
 * @note destroy 在释放最后引用的线程执行，接收 box 且恰好调用一次。
 */
C_API void c_atomic_rc_box_unref_full (void* box, CDestroyNotify destroy);

/**
 * @brief 获取原子引用计数内存块的 payload 大小。
 * @param box: 有效的原子引用计数 payload，不可为 NULL。
 * @return 创建 box 时指定的字节数。
 */
C_API size_t c_atomic_rc_box_size (const void* box);

C_END_EXTERN_C

#endif
