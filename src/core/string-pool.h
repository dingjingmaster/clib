#ifndef CLIB_STRING_POOL_H
#define CLIB_STRING_POOL_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CStringPool CStringPool;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建稳定地址字符串池。
 * @param blockSize: 常规存储块大小；0 使用默认值。
 * @return 新字符串池；失败时返回 NULL 并设置 errno。
 * @note 字符串池不是线程安全的，使用 c_string_pool_free() 释放。
 */
C_API CStringPool* c_string_pool_new (size_t blockSize);

/**
 * @brief 释放字符串池和全部借用字符串。
 * @param pool: 字符串池，可以为 NULL。
 */
C_API void c_string_pool_free (CStringPool* pool);

/**
 * @brief 清空字符串池。
 * @param pool: 有效字符串池。
 * @note 清空后此前返回的全部指针失效。
 */
C_API void c_string_pool_clear (CStringPool* pool);

/**
 * @brief 复制 NUL 终止字符串到池中。
 * @param pool: 有效字符串池。
 * @param text: 来源字符串。
 * @return 池拥有的稳定地址；失败返回 NULL 并设置 errno。
 */
C_API const char* c_string_pool_insert (CStringPool* pool, const char* text);

/**
 * @brief 复制指定字节到池中并追加 NUL。
 * @param pool: 有效字符串池。
 * @param data: 来源字节；size 为 0 时可以为 NULL。
 * @param size: 正文字节数。
 * @return 池拥有的稳定地址；失败返回 NULL 并设置 errno。
 */
C_API const char* c_string_pool_insert_length (CStringPool* pool, const char* data, size_t size);

/**
 * @brief 按值去重并保存 NUL 终止字符串。
 * @param pool: 有效字符串池。
 * @param text: 来源字符串。
 * @return 相同值共享的稳定地址；失败返回 NULL 并设置 errno。
 */
C_API const char* c_string_pool_intern (CStringPool* pool, const char* text);

/**
 * @brief 按值去重并保存指定字节。
 * @param pool: 有效字符串池。
 * @param data: 来源字节；size 为 0 时可以为 NULL。
 * @param size: 正文字节数。
 * @return 相同字节值共享的稳定地址；失败返回 NULL 并设置 errno。
 */
C_API const char* c_string_pool_intern_length (CStringPool* pool, const char* data, size_t size);

C_END_EXTERN_C

#endif
