#ifndef CLIB_REGEX_H
#define CLIB_REGEX_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CRegex          CRegex;
typedef struct _CRegexMatchInfo CRegexMatchInfo;

typedef struct
{
    size_t start;
    size_t end;
} CRegexCapture;

enum
{
    C_REGEX_CASELESS = 1u << 0,
    C_REGEX_MULTILINE = 1u << 1,
    C_REGEX_DOTALL = 1u << 2,
    C_REGEX_EXTENDED = 1u << 3
};

/**
 * @brief 编译 UTF-8 PCRE2 正则表达式。
 * @param pattern: UTF-8 正则表达式视图。
 * @param errorOffset: 接收编译错误偏移的位置，不可为 NULL；成功时写入 pattern.size。
 * @return 成功时返回新正则对象；参数、UTF-8 或语法无效时返回 NULL 并设置 errno。
 * @note PCRE2 以固定版本私有静态源码内置，不依赖系统正则库。
 */
C_API CRegex* c_regex_new (CStringView pattern, size_t* errorOffset);
/** @brief 按 flags 编译 UTF-8 PCRE2 正则表达式。 */
C_API CRegex* c_regex_new_full (CStringView pattern, unsigned int flags, size_t* errorOffset);
/** @brief 返回编译正则时使用的 UTF-8 pattern 借用视图；regex 为 NULL 时返回空视图。 */
C_API CStringView c_regex_get_pattern (const CRegex* regex);
/** @brief 返回编译 pattern 中的捕获组数量，不包含完整匹配；regex 为 NULL 时返回 0。 */
C_API size_t c_regex_get_capture_count (const CRegex* regex);
/** @brief 查询命名捕获组编号；未知名称返回 ENOENT 且不修改 number。 */
C_API int c_regex_get_string_number (const CRegex* regex, CStringView name, size_t* number);
/** @brief 将 UTF-8 文本转义成可作为正则字面量匹配的 pattern。 */
C_API int c_regex_escape_string (CStringView text, char** result);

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
/** @brief 从指定 UTF-8 字节边界开始执行正则匹配；startOffset 可等于 text.size。 */
C_API int c_regex_match_from (const CRegex* regex, CStringView text, size_t startOffset, bool* matched);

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
/** @brief 从指定 UTF-8 字节边界开始执行匹配并返回捕获范围。 */
C_API int c_regex_match_captures_from (const CRegex* regex, CStringView text, size_t startOffset,
                                       CRegexCapture* captures, size_t capacity, size_t* count);

/**
 * @brief 创建一个拥有输入文本和捕获范围的匹配结果对象。
 * @param regex: 已编译正则对象，不可为 NULL。
 * @param text: UTF-8 待匹配文本视图。
 * @return 成功时返回结果对象；未匹配时返回对象但 c_regex_match_info_has_match() 为 false；失败时返回 NULL。
 * @note 结果对象复制 text，因此其生命周期独立于输入视图和 regex。
 */
C_API CRegexMatchInfo* c_regex_match_info_new (const CRegex* regex, CStringView text);
/** @brief 从指定 UTF-8 字节边界开始创建匹配结果对象。 */
C_API CRegexMatchInfo* c_regex_match_info_new_from (const CRegex* regex, CStringView text, size_t startOffset);

/** @brief 释放匹配结果对象。 */
C_API void c_regex_match_info_free (CRegexMatchInfo* info);

/** @brief 判断结果对象是否包含匹配。 */
C_API bool c_regex_match_info_has_match (const CRegexMatchInfo* info);

/** @brief 返回匹配对象持有的原始输入文本借用视图；info 为 NULL 时返回空视图。 */
C_API CStringView c_regex_match_info_get_subject (const CRegexMatchInfo* info);

/** @brief 获取完整匹配及所有捕获组的数量。 */
C_API size_t c_regex_match_info_count (const CRegexMatchInfo* info);

/**
 * @brief 获取指定捕获组的范围和文本。
 * @param info: 匹配结果对象，不可为 NULL。
 * @param index: 捕获组索引，0 表示完整匹配。
 * @param capture: 接收范围的位置，不可为 NULL。
 * @param value: 接收匹配文本视图的位置，不可为 NULL；未参与匹配的组返回空视图。
 * @return 成功返回 0；参数或索引无效时返回 -1 并设置 errno。
 * @note 返回的文本视图仅在 info 存活期间有效。
 */
C_API int c_regex_match_info_get_capture (const CRegexMatchInfo* info, size_t index, CRegexCapture* capture,
                                          CStringView* value);
/** @brief 按命名捕获组读取范围和文本；未知名称返回 ENOENT。 */
C_API int c_regex_match_info_get_named_capture (const CRegexMatchInfo* info, CStringView name, CRegexCapture* capture,
                                                CStringView* value);
/** @brief 复制指定捕获组文本；未参与匹配的组返回空字符串。 */
C_API int c_regex_match_info_fetch (const CRegexMatchInfo* info, size_t index, char** value);
/** @brief 按命名捕获组复制文本；未知名称返回 ENOENT。 */
C_API int c_regex_match_info_fetch_named (const CRegexMatchInfo* info, CStringView name, char** value);
/** @brief 复制完整匹配及所有捕获组文本；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。 */
C_API int c_regex_match_info_fetch_all (const CRegexMatchInfo* info, char*** values, size_t* count);
/** @brief 获取指定捕获组的起止字节位置；未参与匹配的组返回 SIZE_MAX/SIZE_MAX。 */
C_API int c_regex_match_info_fetch_pos (const CRegexMatchInfo* info, size_t index, size_t* start, size_t* end);
/** @brief 按命名捕获组获取起止字节位置；未知名称返回 ENOENT。 */
C_API int c_regex_match_info_fetch_named_pos (const CRegexMatchInfo* info, CStringView name, size_t* start,
                                              size_t* end);
/** @brief 按当前匹配展开反向引用文本；支持 `\\0`、`\\1` 和 `\\g{name}`。 */
C_API int c_regex_match_info_expand_references (const CRegexMatchInfo* info, CStringView text, char** result);
/** 前进到下一个匹配；无后续匹配时 matched 为 false。 */
C_API int c_regex_match_info_next (CRegexMatchInfo* info, bool* matched);

/** 替换文本中的全部正则匹配；支持 `\\1` 和 `\\g{1}` 反向引用。 */
C_API int c_regex_replace (const CRegex* regex, CStringView text, CStringView replacement, char** result,
                           size_t* replacements);
/** 从指定 UTF-8 字节边界开始替换；起始偏移前的文本原样保留。 */
C_API int c_regex_replace_from (const CRegex* regex, CStringView text, size_t startOffset, CStringView replacement,
                                char** result, size_t* replacements);
/** 按字面量替换文本中的全部正则匹配；不展开 replacement 中的反向引用。 */
C_API int c_regex_replace_literal (const CRegex* regex, CStringView text, CStringView replacement, char** result,
                                   size_t* replacements);
/** 从指定 UTF-8 字节边界开始执行字面量替换；起始偏移前的文本原样保留。 */
C_API int c_regex_replace_literal_from (const CRegex* regex, CStringView text, size_t startOffset,
                                        CStringView replacement, char** result, size_t* replacements);

/** @brief 检查 replacement 语法并报告是否包含反向引用。 */
C_API int c_regex_check_replacement (CStringView replacement, bool* hasReferences);

/** 按全部正则匹配分割文本；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。 */
C_API int c_regex_split (const CRegex* regex, CStringView text, char*** values, size_t* count);
/** 从指定 UTF-8 字节边界开始分割文本；起始偏移前文本不进入结果。 */
C_API int c_regex_split_from (const CRegex* regex, CStringView text, size_t startOffset, char*** values, size_t* count);

C_END_EXTERN_C

#endif
