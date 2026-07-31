#ifndef CLIB_MEMORY_H
#define CLIB_MEMORY_H

#include <clib/macro.h>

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
 * @brief 释放内存块。
 * @param ptr: 需要释放的内存块；可以为 NULL。
 * @note ptr 必须来自兼容的 malloc() 家族或 clib 内存分配函数；调用后不得继续使用。
 */
C_API void c_free (void* ptr);

C_END_EXTERN_C

#endif
