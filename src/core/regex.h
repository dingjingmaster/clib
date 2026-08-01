#ifndef CLIB_REGEX_H
#define CLIB_REGEX_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CRegex CRegex;

typedef struct
{
    size_t start;
    size_t end;
} CRegexCapture;

/**
 * @brief 编译 UTF-8 PCRE2 正则表达式。
 * @param pattern: UTF-8 正则表达式视图。
 * @param errorOffset: 接收编译错误偏移的位置，不可为 NULL；成功时写入 pattern.size。
 * @return 成功时返回新正则对象；参数、UTF-8 或语法无效时返回 NULL 并设置 errno。
 * @note PCRE2 以固定版本私有静态源码内置，不依赖系统正则库。
 */
C_API CRegex* c_regex_new (CStringView pattern, size_t* errorOffset);

/**
 * @brief 释放正则对象。
 * @param regex: 正则对象，可以为 NULL。
 */
C_API void c_regex_free (CRegex* regex);

/**
 * @brief 在 UTF-8 文本中执行受资源限制的正则匹配。
 * @param regex: 已编译正则对象，不可为 NULL。
 * @param text: UTF-8 待匹配文本视图。
 * @param matched: 接收是否匹配的位置，不可为 NULL。
 * @return 成功返回 0；参数/UTF-8 无效、内存不足或达到匹配资源限制时返回 -1 并设置 errno。
 * @note 未匹配不是错误；匹配资源限制由内置适配层统一设置。
 */
C_API int c_regex_match (const CRegex* regex, CStringView text, bool* matched);

/**
 * @brief 在 UTF-8 文本中执行匹配并返回捕获范围。
 * @param regex: 已编译正则对象，不可为 NULL。
 * @param text: UTF-8 待匹配文本视图。
 * @param captures: 接收捕获范围的数组；可为 NULL 以仅查询所需容量。
 * @param capacity: captures 数组容量。
 * @param count: 接收捕获数量的位置，不可为 NULL；无匹配时写入 0。
 * @return 成功返回 0；容量不足、参数/UTF-8 无效、内存不足或达到匹配资源限制时返回 -1 并设置 errno。
 * @note captures[0] 是完整匹配；未参与匹配的可选捕获使用 SIZE_MAX 作为 start/end。
 */
C_API int c_regex_match_captures (const CRegex* regex, CStringView text, CRegexCapture* captures, size_t capacity,
                                  size_t* count);

C_END_EXTERN_C

#endif
