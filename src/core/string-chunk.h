#ifndef CLIB_STRING_CHUNK_H
#define CLIB_STRING_CHUNK_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CStringChunk CStringChunk;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建字符串块。
 * @param blockSize: 单个块的建议容量；为 0 时使用默认容量。
 * @return 新字符串块；失败时返回 NULL 并设置 errno。
 * @note 字符串块按需分配存储，使用 c_string_chunk_free() 释放。
 */
C_API CStringChunk* c_string_chunk_new (size_t blockSize);

/**
 * @brief 释放字符串块及其中的所有字符串。
 * @param chunk: 字符串块，可以为 NULL。
 * @note 释放后由该块返回的所有字符串指针均失效。
 */
C_API void c_string_chunk_free (CStringChunk* chunk);

/**
 * @brief 复制并插入 NUL 终止字符串。
 * @param chunk: 有效字符串块。
 * @param text: NUL 终止字符串，不可为 NULL。
 * @return 块内拥有的借用字符串；失败时返回 NULL 并设置 errno。
 * @note 返回值只在 chunk 释放前有效；插入不会验证 UTF-8。
 */
C_API const char* c_string_chunk_insert (CStringChunk* chunk, const char* text);

/**
 * @brief 复制并插入指定长度的字节串。
 * @param chunk: 有效字符串块。
 * @param data: 输入字节；size 为 0 时可以为 NULL。
 * @param size: 输入字节数。
 * @return 块内拥有的 NUL 终止借用字符串；失败时返回 NULL 并设置 errno。
 * @note 正文可以包含内嵌 NUL；返回值只在 chunk 释放前有效。
 */
C_API const char* c_string_chunk_insert_length (CStringChunk* chunk, const char* data, size_t size);

C_END_EXTERN_C

#endif
