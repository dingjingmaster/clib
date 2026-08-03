#ifndef CLIB_STRV_BUILDER_H
#define CLIB_STRV_BUILDER_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CStrvBuilder CStrvBuilder;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 创建空的字符串向量构建器。
 * @return 新构建器；失败时返回 NULL 并设置 errno。
 * @note 使用 c_strv_builder_unref() 释放返回值。
 */
C_API CStrvBuilder* c_strv_builder_new (void);

/**
 * @brief 增加构建器引用。
 * @param builder: 有效构建器。
 * @return 同一构建器；参数无效时返回 NULL 并设置 errno。
 * @note 引用计数操作线程安全，但构建器内容修改不承诺并发安全。
 */
C_API CStrvBuilder* c_strv_builder_ref (CStrvBuilder* builder);

/**
 * @brief 释放构建器引用。
 * @param builder: 构建器，可以为 NULL。
 */
C_API void c_strv_builder_unref (CStrvBuilder* builder);

/**
 * @brief 复制并追加一个字符串。
 * @param builder: 有效构建器。
 * @param value: NUL 终止字符串，不可为 NULL。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 */
C_API int c_strv_builder_add (CStrvBuilder* builder, const char* value);

/**
 * @brief 原子地复制并追加多个字符串。
 * @param builder: 有效构建器。
 * @param values: 包含 count 个非 NULL 字符串的数组；count 为 0 时可为 NULL。
 * @param count: 追加数量。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 失败时不追加任何元素。
 */
C_API int c_strv_builder_add_many (CStrvBuilder* builder, const char* const* values, size_t count);

/**
 * @brief 接管并追加一个 libc 兼容字符串。
 * @param builder: 有效构建器。
 * @param value: 需要转移所有权的字符串，不可为 NULL。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 仅成功时接管 value。
 */
C_API int c_strv_builder_add_take (CStrvBuilder* builder, char* value);

/**
 * @brief 导出并清空当前字符串向量。
 * @param builder: 有效构建器。
 * @param values: 接收拥有型 NUL 终止字符串向量的位置。
 * @param count: 接收元素数的位置。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 成功后 builder 可继续使用；结果使用 c_strv_free(*values, *count) 释放。
 */
C_API int c_strv_builder_end (CStrvBuilder* builder, char*** values, size_t* count);

C_END_EXTERN_C

#endif
