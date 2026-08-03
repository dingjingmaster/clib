#ifndef CLIB_MEMORY_H
#define CLIB_MEMORY_H

#include <clib/macro.h>
#include <clib/types.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 分配指定大小的未初始化内存。
 * @param size: 需要分配的字节数。
 * @return 成功时返回新分配的内存；失败时返回 NULL。
 * @note 返回的内存可以使用 c_free() 或 free() 释放。零长度分配行为与 malloc() 一致。
 */
C_API void* c_malloc (size_t size);

/**
 * @brief 分配指定大小并清零的内存。
 * @param size: 需要分配的字节数。
 * @return 成功时返回新分配的零初始化内存；失败时返回 NULL。
 * @note 返回的内存可以使用 c_free() 或 free() 释放。零长度分配行为与 malloc() 一致。
 */
C_API void* c_malloc0 (size_t size);

/**
 * @brief 分配数组内存并将全部字节初始化为零。
 * @param count: 元素数量。
 * @param size: 每个元素的字节数。
 * @return 成功时返回新分配的内存；失败时返回 NULL。
 * @note 返回的内存可以使用 c_free() 或 free() 释放。参数行为与 calloc() 一致。
 */
C_API void* c_calloc (size_t count, size_t size);

/**
 * @brief 调整已分配内存块的大小。
 * @param ptr: 需要调整的内存块；可以为 NULL。
 * @param size: 新的内存块大小，单位为字节。
 * @return 成功时返回调整后的内存块；失败时返回 NULL。
 * @note 返回的内存可以使用 c_free() 或 free() 释放。零长度调整行为与 realloc() 一致。
 */
C_API void* c_realloc (void* ptr, size_t size);

/**
 * @brief 分配包含指定数量元素的未初始化数组内存。
 * @param count: 元素数量。
 * @param elementSize: 每个元素的字节数。
 * @return 成功时返回新分配的内存；失败时返回 NULL 并设置 errno。
 * @note 乘法溢出时设置 EOVERFLOW。返回值使用 c_free() 或 free() 释放。
 */
C_API void* c_malloc_array (size_t count, size_t elementSize);

/**
 * @brief 分配包含指定数量元素的数组并将全部字节初始化为零。
 * @param count: 元素数量。
 * @param elementSize: 每个元素的字节数。
 * @return 成功时返回新分配的内存；失败时返回 NULL 并设置 errno。
 * @note 乘法溢出时设置 EOVERFLOW。返回值使用 c_free() 或 free() 释放。
 */
C_API void* c_calloc_array (size_t count, size_t elementSize);

/**
 * @brief 调整数组内存块的元素数量。
 * @param ptr: 需要调整的内存块；可以为 NULL。
 * @param count: 新的元素数量。
 * @param elementSize: 每个元素的字节数。
 * @return 成功时返回调整后的内存块；失败时返回 NULL 并设置 errno。
 * @note 失败时 ptr 仍然有效；乘法溢出时设置 EOVERFLOW。零总大小行为与 realloc() 一致。
 */
C_API void* c_realloc_array (void* ptr, size_t count, size_t elementSize);

/**
 * @brief 复制指定长度的内存。
 * @param data: 需要复制的数据；size 为 0 时可以为 NULL。
 * @param size: 需要复制的字节数。
 * @return 成功时返回独立副本；失败时返回 NULL 并设置 errno。
 * @note 返回值使用 c_free() 或 free() 释放。size 为 0 时返回 NULL，表示有效空副本。
 */
C_API void* c_memdup (const void* data, size_t size);

/**
 * @brief 将指定内存范围的全部字节清零。
 * @param data: 需要清零的内存；size 为 0 时可以为 NULL。
 * @param size: 需要清零的字节数。
 * @return 成功时返回 0；参数无效时返回 -1 并设置 errno。
 * @note 该函数不提供不可被编译器消除的安全擦除保证。
 */
C_API int c_memzero (void* data, size_t size);

/**
 * @brief 释放内存块。
 * @param ptr: 需要释放的内存块；可以为 NULL。
 * @note ptr 必须来自兼容的 malloc() 家族或 clib 内存分配函数；调用后不得继续使用。
 */
C_API void c_free (void* ptr);

/**
 * @brief 清理指针并调用其析构回调。
 * @param pointer: 指向拥有型指针的位置；可以为 NULL。
 * @param destroy: 析构回调；pointer 或 *pointer 为 NULL 时不调用。
 * @note 成功清理后将 *pointer 设为 NULL；回调执行前先清空位置，支持回调间接观察该位置。
 */
C_API void c_clear_pointer (void* pointer, CDestroyNotify destroy);

/**
 * @brief 取出指针并将原位置清空。
 * @param pointer: 指向拥有型指针的位置；可以为 NULL。
 * @return 原指针；pointer 为 NULL 时返回 NULL。
 */
C_API void* c_steal_pointer (void* pointer);

/** @brief 将指针位置清零，不释放原指针。 */
C_API void c_nullify_pointer (void* pointer);

C_END_EXTERN_C

#endif
