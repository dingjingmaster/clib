#ifndef CLIB_BYTES_H
#define CLIB_BYTES_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CBytes CBytes;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 销毁 CBytes 所持有数据的回调函数。
 * @param data: 构造时交给 CBytes 的数据。
 * @param size: 数据字节数。
 * @param userData: 构造时提供的调用方数据。
 * @note 回调在释放最后一个引用的线程执行，返回后 CBytes 对象自身被释放。
 */
typedef void (*CBytesDestroyNotify) (void* data, size_t size, void* userData);

/**
 * @brief 复制数据并创建不可变共享字节对象。
 * @param data: 需要复制的数据；size 为 0 时可以为 NULL。
 * @param size: 数据字节数。
 * @return 成功时返回新对象；失败时返回 NULL 并设置 errno。
 * @note 返回值由调用方拥有，使用 c_bytes_unref() 释放。
 */
C_API CBytes* c_bytes_new (const void* data, size_t size);

/**
 * @brief 接管 libc 兼容缓冲区并创建不可变共享字节对象。
 * @param data: 需要接管的数据；size 为 0 时可以为 NULL。
 * @param size: 数据字节数。
 * @return 成功时返回新对象；失败时返回 NULL 并设置 errno。
 * @note 仅成功时接管 data；最后一个引用使用 c_free() 释放 data。
 */
C_API CBytes* c_bytes_new_take (void* data, size_t size);

/**
 * @brief 长期借用静态数据并创建不可变共享字节对象。
 * @param data: 进程生命周期内有效的数据；size 为 0 时可以为 NULL。
 * @param size: 数据字节数。
 * @return 成功时返回新对象；失败时返回 NULL 并设置 errno。
 * @note 不接管 data；调用方必须保证数据不被修改且不会提前失效。
 */
C_API CBytes* c_bytes_new_static (const void* data, size_t size);

/**
 * @brief 使用自定义销毁回调创建不可变共享字节对象。
 * @param data: 需要交给对象的数据；size 为 0 时可以为 NULL。
 * @param size: 数据字节数。
 * @param destroy: 最后一个引用释放时调用的函数；可以为 NULL。
 * @param userData: 原样传给 destroy 的调用方数据。
 * @return 成功时返回新对象；失败时返回 NULL 并设置 errno。
 * @note 仅成功时接管 data/userData 生命周期；destroy 为 NULL 时长期借用 data。
 */
C_API CBytes* c_bytes_new_with_destroy (void* data, size_t size, CBytesDestroyNotify destroy, void* userData);

/**
 * @brief 增加不可变共享字节对象的引用。
 * @param bytes: 有效对象，不可为 NULL。
 * @return bytes 的新共享引用。
 * @note 引用操作保证线程安全。
 */
C_API CBytes* c_bytes_ref (CBytes* bytes);

/**
 * @brief 释放不可变共享字节对象的一个引用。
 * @param bytes: 有效对象，不可为 NULL。
 * @note 最后一个引用释放时在当前线程执行销毁回调。
 */
C_API void c_bytes_unref (CBytes* bytes);

/**
 * @brief 获取不可变字节数据。
 * @param bytes: 有效对象，不可为 NULL。
 * @return 只读借用数据；空对象可以返回 NULL。
 * @note 返回值在任一持有相同数据的 CBytes 引用存活期间有效，不得修改或释放。
 */
C_API const void* c_bytes_data (const CBytes* bytes);

/**
 * @brief 获取不可变字节数据的长度。
 * @param bytes: 有效对象，不可为 NULL。
 * @return 数据字节数。
 */
C_API size_t c_bytes_size (const CBytes* bytes);

C_END_EXTERN_C

#endif
