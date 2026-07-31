#ifndef CLIB_BYTES_H
#define CLIB_BYTES_H

#include <clib/macro.h>

#include <stdbool.h>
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

/**
 * @brief 创建共享指定字节范围的新对象。
 * @param bytes: 作为范围来源的有效对象，不可为 NULL。
 * @param offset: 范围起始字节偏移。
 * @param length: 范围字节数。
 * @return 成功时返回新共享引用；越界时返回 NULL 并设置 errno。
 * @note 返回对象持有根数据引用，不复制字节；使用 c_bytes_unref() 释放。
 */
C_API CBytes* c_bytes_slice (CBytes* bytes, size_t offset, size_t length);

/**
 * @brief 获取经过溢出和边界检查的字节区域。
 * @param bytes: 有效对象，不可为 NULL。
 * @param elementSize: 每个元素的字节数，必须大于 0。
 * @param offset: 相对数据起点的字节偏移。
 * @param count: 区域包含的元素数量。
 * @return 成功时返回只读借用区域；参数无效、溢出或越界时返回 NULL 并设置 errno。
 * @note count 可以为 0；空 bytes 的有效空区域也可能返回 NULL。
 */
C_API const void* c_bytes_region (const CBytes* bytes, size_t elementSize, size_t offset, size_t count);

/**
 * @brief 计算不可变字节值的哈希码。
 * @param bytes: 有效对象，不可为 NULL。
 * @return 基于全部字节内容和顺序的哈希码。
 */
C_API size_t c_bytes_hash (const CBytes* bytes);

/**
 * @brief 判断两个不可变字节对象是否具有相同内容。
 * @param left: 左侧有效对象，不可为 NULL。
 * @param right: 右侧有效对象，不可为 NULL。
 * @return 长度和全部字节相同时返回 true，否则返回 false。
 */
C_API bool c_bytes_equal (const CBytes* left, const CBytes* right);

/**
 * @brief 按无符号字节的字典序比较两个对象。
 * @param left: 左侧有效对象，不可为 NULL。
 * @param right: 右侧有效对象，不可为 NULL。
 * @return left 小于、等于或大于 right 时分别返回负数、0 或正数。
 */
C_API int c_bytes_compare (const CBytes* left, const CBytes* right);

/**
 * @brief 消费一个引用并返回调用方拥有的 libc 兼容缓冲区。
 * @param bytes: 需要转换的有效对象，不可为 NULL。
 * @param data: 接收缓冲区的位置，不可为 NULL。
 * @param size: 接收字节数的位置，不可为 NULL。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 仅成功时消费 bytes 并写入输出；空数据成功时 *data 为 NULL。使用 c_free() 或 free() 释放 *data。
 */
C_API int c_bytes_unref_to_data (CBytes* bytes, void** data, size_t* size);

C_END_EXTERN_C

#endif
