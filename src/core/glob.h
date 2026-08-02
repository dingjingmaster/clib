#ifndef CLIB_GLOB_H
#define CLIB_GLOB_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef struct _CGlobPattern CGlobPattern;

/**
 * @brief 按简单 glob 模式匹配原始字节视图。
 * @param pattern: 模式视图；支持 `*`、`?`、`[]` 字符类和反斜杠转义。
 * @param text: 待匹配的原始字节视图。
 * @param matched: 接收是否匹配的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或模式语法无效时返回 -1 并设置 errno。
 * @note 模式按字节而非 locale 或 Unicode 字符匹配；`*` 可以匹配空字节序列。
 */
C_API int c_glob_match (CStringView pattern, CStringView text, bool* matched);

/** @brief 编译并复制一个可复用的 Glob 模式；非法模式返回 NULL。 */
C_API CGlobPattern* c_glob_pattern_new (CStringView pattern);

/** @brief 复制已编译的 Glob 模式。 */
C_API CGlobPattern* c_glob_pattern_copy (const CGlobPattern* pattern);

/** @brief 释放已编译的 Glob 模式。 */
C_API void c_glob_pattern_free (CGlobPattern* pattern);

/** @brief 使用已编译的 Glob 模式匹配文本。 */
C_API int c_glob_pattern_match (const CGlobPattern* pattern, CStringView text, bool* matched);

/** @brief 判断两个已编译的 Glob 模式是否字节相等。 */
C_API bool c_glob_pattern_equal (const CGlobPattern* first, const CGlobPattern* second);

C_END_EXTERN_C

#endif
