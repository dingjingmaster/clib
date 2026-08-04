#ifndef CLIB_UNICODE_H
#define CLIB_UNICODE_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief Unicode General_Category 类别。
 */
typedef enum
{
    C_UNICODE_CATEGORY_Cc,
    C_UNICODE_CATEGORY_Cf,
    C_UNICODE_CATEGORY_Cn,
    C_UNICODE_CATEGORY_Co,
    C_UNICODE_CATEGORY_Cs,
    C_UNICODE_CATEGORY_Ll,
    C_UNICODE_CATEGORY_Lm,
    C_UNICODE_CATEGORY_Lo,
    C_UNICODE_CATEGORY_Lt,
    C_UNICODE_CATEGORY_Lu,
    C_UNICODE_CATEGORY_Mc,
    C_UNICODE_CATEGORY_Me,
    C_UNICODE_CATEGORY_Mn,
    C_UNICODE_CATEGORY_Nd,
    C_UNICODE_CATEGORY_Nl,
    C_UNICODE_CATEGORY_No,
    C_UNICODE_CATEGORY_Pc,
    C_UNICODE_CATEGORY_Pd,
    C_UNICODE_CATEGORY_Pe,
    C_UNICODE_CATEGORY_Pf,
    C_UNICODE_CATEGORY_Pi,
    C_UNICODE_CATEGORY_Po,
    C_UNICODE_CATEGORY_Ps,
    C_UNICODE_CATEGORY_Pt,
    C_UNICODE_CATEGORY_Sc,
    C_UNICODE_CATEGORY_Sk,
    C_UNICODE_CATEGORY_Sm,
    C_UNICODE_CATEGORY_So,
    C_UNICODE_CATEGORY_Zl,
    C_UNICODE_CATEGORY_Zp,
    C_UNICODE_CATEGORY_Zs
} CUnicodeCategory;

/**
 * @brief Unicode 正规化形式。
 */
typedef enum
{
    C_UNICODE_NORMALIZATION_NFD,
    C_UNICODE_NORMALIZATION_NFC,
    C_UNICODE_NORMALIZATION_NFKD,
    C_UNICODE_NORMALIZATION_NFKC
} CUnicodeNormalizationForm;

/**
 * @brief Unicode Script 类别。
 */
typedef enum
{
#include "generated/unicode-script-enum.h"
} CUnicodeScript;

/**
 * @brief Unicode Line_Break 类别。
 */
typedef enum
{
    C_UNICODE_LINE_BREAK_AI,
    C_UNICODE_LINE_BREAK_AK,
    C_UNICODE_LINE_BREAK_AL,
    C_UNICODE_LINE_BREAK_AP,
    C_UNICODE_LINE_BREAK_AS,
    C_UNICODE_LINE_BREAK_B2,
    C_UNICODE_LINE_BREAK_BA,
    C_UNICODE_LINE_BREAK_BB,
    C_UNICODE_LINE_BREAK_BK,
    C_UNICODE_LINE_BREAK_CB,
    C_UNICODE_LINE_BREAK_CJ,
    C_UNICODE_LINE_BREAK_CL,
    C_UNICODE_LINE_BREAK_CM,
    C_UNICODE_LINE_BREAK_CP,
    C_UNICODE_LINE_BREAK_CR,
    C_UNICODE_LINE_BREAK_EB,
    C_UNICODE_LINE_BREAK_EM,
    C_UNICODE_LINE_BREAK_EX,
    C_UNICODE_LINE_BREAK_GL,
    C_UNICODE_LINE_BREAK_H2,
    C_UNICODE_LINE_BREAK_H3,
    C_UNICODE_LINE_BREAK_HH,
    C_UNICODE_LINE_BREAK_HL,
    C_UNICODE_LINE_BREAK_HY,
    C_UNICODE_LINE_BREAK_ID,
    C_UNICODE_LINE_BREAK_IN,
    C_UNICODE_LINE_BREAK_IS,
    C_UNICODE_LINE_BREAK_JL,
    C_UNICODE_LINE_BREAK_JT,
    C_UNICODE_LINE_BREAK_JV,
    C_UNICODE_LINE_BREAK_LF,
    C_UNICODE_LINE_BREAK_NL,
    C_UNICODE_LINE_BREAK_NS,
    C_UNICODE_LINE_BREAK_NU,
    C_UNICODE_LINE_BREAK_OP,
    C_UNICODE_LINE_BREAK_PO,
    C_UNICODE_LINE_BREAK_PR,
    C_UNICODE_LINE_BREAK_QU,
    C_UNICODE_LINE_BREAK_RI,
    C_UNICODE_LINE_BREAK_SA,
    C_UNICODE_LINE_BREAK_SG,
    C_UNICODE_LINE_BREAK_SP,
    C_UNICODE_LINE_BREAK_SY,
    C_UNICODE_LINE_BREAK_VF,
    C_UNICODE_LINE_BREAK_VI,
    C_UNICODE_LINE_BREAK_WJ,
    C_UNICODE_LINE_BREAK_XX,
    C_UNICODE_LINE_BREAK_ZW,
    C_UNICODE_LINE_BREAK_ZWJ
} CUnicodeLineBreakClass;

/**
 * @brief Unicode East_Asian_Width 类别。
 */
typedef enum
{
    C_UNICODE_EAST_ASIAN_WIDTH_A,
    C_UNICODE_EAST_ASIAN_WIDTH_F,
    C_UNICODE_EAST_ASIAN_WIDTH_H,
    C_UNICODE_EAST_ASIAN_WIDTH_N,
    C_UNICODE_EAST_ASIAN_WIDTH_Na,
    C_UNICODE_EAST_ASIAN_WIDTH_W
} CUnicodeEastAsianWidth;

/**
 * @brief Unicode Bidi_Class 类别。
 */
typedef enum
{
    C_UNICODE_BIDI_AL,
    C_UNICODE_BIDI_AN,
    C_UNICODE_BIDI_B,
    C_UNICODE_BIDI_BN,
    C_UNICODE_BIDI_CS,
    C_UNICODE_BIDI_EN,
    C_UNICODE_BIDI_ES,
    C_UNICODE_BIDI_ET,
    C_UNICODE_BIDI_FSI,
    C_UNICODE_BIDI_L,
    C_UNICODE_BIDI_LRE,
    C_UNICODE_BIDI_LRI,
    C_UNICODE_BIDI_LRO,
    C_UNICODE_BIDI_NSM,
    C_UNICODE_BIDI_ON,
    C_UNICODE_BIDI_PDF,
    C_UNICODE_BIDI_PDI,
    C_UNICODE_BIDI_R,
    C_UNICODE_BIDI_RLE,
    C_UNICODE_BIDI_RLI,
    C_UNICODE_BIDI_RLO,
    C_UNICODE_BIDI_S,
    C_UNICODE_BIDI_WS
} CUnicodeBidiClass;

/**
 * @brief Unicode Grapheme_Cluster_Break 类别。
 */
typedef enum
{
    C_UNICODE_GRAPHEME_BREAK_OTHER,
    C_UNICODE_GRAPHEME_BREAK_CR,
    C_UNICODE_GRAPHEME_BREAK_LF,
    C_UNICODE_GRAPHEME_BREAK_CONTROL,
    C_UNICODE_GRAPHEME_BREAK_EXTEND,
    C_UNICODE_GRAPHEME_BREAK_ZWJ,
    C_UNICODE_GRAPHEME_BREAK_REGIONAL_INDICATOR,
    C_UNICODE_GRAPHEME_BREAK_PREPEND,
    C_UNICODE_GRAPHEME_BREAK_SPACING_MARK,
    C_UNICODE_GRAPHEME_BREAK_L,
    C_UNICODE_GRAPHEME_BREAK_V,
    C_UNICODE_GRAPHEME_BREAK_T,
    C_UNICODE_GRAPHEME_BREAK_LV,
    C_UNICODE_GRAPHEME_BREAK_LVT
} CUnicodeGraphemeBreakClass;

/**
 * @brief Unicode Indic_Conjunct_Break 类别。
 */
typedef enum
{
    C_UNICODE_INDIC_CONJUNCT_BREAK_NONE,
    C_UNICODE_INDIC_CONJUNCT_BREAK_LINKER,
    C_UNICODE_INDIC_CONJUNCT_BREAK_CONSONANT,
    C_UNICODE_INDIC_CONJUNCT_BREAK_EXTEND
} CUnicodeIndicConjunctBreakClass;

/**
 * @brief Unicode Word_Break 类别。
 */
typedef enum
{
    C_UNICODE_WORD_BREAK_OTHER,
    C_UNICODE_WORD_BREAK_DOUBLE_QUOTE,
    C_UNICODE_WORD_BREAK_SINGLE_QUOTE,
    C_UNICODE_WORD_BREAK_HEBREW_LETTER,
    C_UNICODE_WORD_BREAK_CR,
    C_UNICODE_WORD_BREAK_LF,
    C_UNICODE_WORD_BREAK_NEWLINE,
    C_UNICODE_WORD_BREAK_EXTEND,
    C_UNICODE_WORD_BREAK_FORMAT,
    C_UNICODE_WORD_BREAK_KATAKANA,
    C_UNICODE_WORD_BREAK_ALETTER,
    C_UNICODE_WORD_BREAK_MIDLETTER,
    C_UNICODE_WORD_BREAK_MIDNUM,
    C_UNICODE_WORD_BREAK_MIDNUMLET,
    C_UNICODE_WORD_BREAK_NUMERIC,
    C_UNICODE_WORD_BREAK_EXTENDNUMLET,
    C_UNICODE_WORD_BREAK_REGIONAL_INDICATOR,
    C_UNICODE_WORD_BREAK_ZWJ,
    C_UNICODE_WORD_BREAK_WSEGSPACE
} CUnicodeWordBreakClass;

/**
 * @brief Unicode Sentence_Break 类别。
 */
typedef enum
{
    C_UNICODE_SENTENCE_BREAK_OTHER,
    C_UNICODE_SENTENCE_BREAK_ATERM,
    C_UNICODE_SENTENCE_BREAK_CR,
    C_UNICODE_SENTENCE_BREAK_CLOSE,
    C_UNICODE_SENTENCE_BREAK_EXTEND,
    C_UNICODE_SENTENCE_BREAK_FORMAT,
    C_UNICODE_SENTENCE_BREAK_LF,
    C_UNICODE_SENTENCE_BREAK_LOWER,
    C_UNICODE_SENTENCE_BREAK_NUMERIC,
    C_UNICODE_SENTENCE_BREAK_OLETTER,
    C_UNICODE_SENTENCE_BREAK_SCONTINUE,
    C_UNICODE_SENTENCE_BREAK_SEP,
    C_UNICODE_SENTENCE_BREAK_SP,
    C_UNICODE_SENTENCE_BREAK_STERM,
    C_UNICODE_SENTENCE_BREAK_UPPER
} CUnicodeSentenceBreakClass;

/**
 * @brief 获取 Unicode General_Category 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 General_Category；未分配码点返回 C_UNICODE_CATEGORY_Cn。
 */
C_API CUnicodeCategory c_unicode_category (uint32_t codePoint);

/**
 * @brief 将 Unicode 码点转换为简单大写映射。
 * @param codePoint: 待转换的码点。
 * @return Unicode 17.0.0 Simple_Uppercase_Mapping 结果；没有映射时返回原值。
 */
C_API uint32_t c_unicode_to_uppercase (uint32_t codePoint);

/**
 * @brief 将 Unicode 码点转换为简单小写映射。
 * @param codePoint: 待转换的码点。
 * @return Unicode 17.0.0 Simple_Lowercase_Mapping 结果；没有映射时返回原值。
 */
C_API uint32_t c_unicode_to_lowercase (uint32_t codePoint);

/**
 * @brief 将 Unicode 码点转换为简单标题大小写映射。
 * @param codePoint: 待转换的码点。
 * @return Unicode 17.0.0 Simple_Titlecase_Mapping 结果；没有映射时返回原值。
 */
C_API uint32_t c_unicode_to_titlecase (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Pattern_Syntax 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Pattern_Syntax 集合时返回 true。
 */
C_API bool c_unicode_is_pattern_syntax (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Terminal_Punctuation 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Terminal_Punctuation 集合时返回 true。
 */
C_API bool c_unicode_is_terminal_punctuation (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Other_Math 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Other_Math 集合时返回 true。
 */
C_API bool c_unicode_is_other_math (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Other_Alphabetic 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Other_Alphabetic 集合时返回 true。
 */
C_API bool c_unicode_is_other_alphabetic (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Diacritic 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Diacritic 集合时返回 true。
 */
C_API bool c_unicode_is_diacritic (uint32_t codePoint);

/**
 * @brief 获取 Unicode Canonical_Combining_Class 值。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 Canonical_Combining_Class 数值；默认类别返回 0。
 */
C_API uint8_t c_unicode_combining_class (uint32_t codePoint);

/**
 * @brief 递归分解一个 Unicode 码点。
 * @param codePoint: 待分解的标量值。
 * @param compatibility: 是否启用兼容分解；为 false 时仅使用规范分解。
 * @param buffer: 接收分解结果的码点缓冲区；capacity 为 0 时可以为 NULL。
 * @param capacity: 缓冲区可容纳的码点数量。
 * @param required: 接收所需码点数量的位置。
 * @return 成功返回 0；码点无效、容量不足或参数无效返回 -1 并设置 errno。
 * @note 数据固定对应 Unicode 17.0.0，并包含 Hangul 算法分解。
 */
C_API int c_unicode_decompose (uint32_t codePoint, bool compatibility, uint32_t* buffer, size_t capacity,
                               size_t* required);

/**
 * @brief 尝试组合两个 Unicode 码点。
 * @param starter: 组合起始码点。
 * @param combining: 待组合码点。
 * @param composed: 接收组合结果的位置，不可为 NULL。
 * @return 存在规范组合映射并写入结果时返回 true，否则返回 false。
 * @note 数据固定对应 Unicode 17.0.0，并包含 Hangul 算法组合。
 */
C_API bool c_unicode_compose (uint32_t starter, uint32_t combining, uint32_t* composed);

/**
 * @brief 将 UTF-8 文本转换为指定 Unicode 正规化形式。
 * @param text: 输入 UTF-8 字节视图。
 * @param form: NFD、NFC、NFKD 或 NFKC。
 * @param buffer: 接收正规化 UTF-8 字节的缓冲区；capacity 为 0 时可以为 NULL。
 * @param capacity: 缓冲区容量，单位为字节。
 * @param required: 接收所需字节数的位置。
 * @return 成功返回 0；编码无效、容量不足、溢出或参数无效返回 -1 并设置 errno。
 * @note 输出不包含隐含 NUL，数据固定对应 Unicode 17.0.0。
 */
C_API int c_unicode_normalize (CStringView text, CUnicodeNormalizationForm form, char* buffer, size_t capacity,
                               size_t* required);

/**
 * @brief 按 Unicode NFKD + 简单小写映射后的 UTF-8 码元顺序比较文本。
 * @note 这是确定性的基础 collation，不读取 locale，不承诺 ICU/UCA 多级权重。
 */
C_API int c_unicode_collate_compare (CStringView left, CStringView right);
/** 获取基础 collation key；结果使用 c_free() 释放。 */
C_API int c_unicode_collate_key (CStringView text, char** key);

/**
 * @brief 获取 Unicode Line_Break 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 Line_Break 类别；未覆盖码点返回 XX。
 */
C_API CUnicodeLineBreakClass c_unicode_line_break_class (uint32_t codePoint);

/**
 * @brief 获取 Unicode East_Asian_Width 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 East_Asian_Width 类别；未覆盖码点返回 N。
 */
C_API CUnicodeEastAsianWidth c_unicode_east_asian_width (uint32_t codePoint);

/**
 * @brief 获取 Unicode Bidi_Class 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 Bidi_Class 类别；未覆盖码点返回 L。
 */
C_API CUnicodeBidiClass c_unicode_bidi_class (uint32_t codePoint);

/**
 * @brief 获取 Unicode Grapheme_Cluster_Break 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 Grapheme_Cluster_Break；未覆盖码点返回 OTHER。
 */
C_API CUnicodeGraphemeBreakClass c_unicode_grapheme_break_class (uint32_t codePoint);

/**
 * @brief 获取 Unicode Indic_Conjunct_Break 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 Indic_Conjunct_Break；未覆盖码点返回 NONE。
 */
C_API CUnicodeIndicConjunctBreakClass c_unicode_indic_conjunct_break_class (uint32_t codePoint);

/**
 * @brief 获取 Unicode Word_Break 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 Word_Break；未覆盖码点返回 OTHER。
 */
C_API CUnicodeWordBreakClass c_unicode_word_break_class (uint32_t codePoint);

/**
 * @brief 获取 Unicode Sentence_Break 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 Sentence_Break；未覆盖码点返回 OTHER。
 */
C_API CUnicodeSentenceBreakClass c_unicode_sentence_break_class (uint32_t codePoint);

/**
 * @brief 获取 Unicode Script 类别。
 * @param codePoint: 待查询的码点。
 * @return Unicode 17.0.0 Scripts 类别；未覆盖码点返回 UNKNOWN。
 */
C_API CUnicodeScript c_unicode_script (uint32_t codePoint);

/**
 * @brief 判断数值是否为 Unicode 标量值。
 * @param codePoint: 待检查的数值。
 * @return 小于等于 U+10FFFF 且不属于 UTF-16 代理项范围时返回 true。
 */
C_API bool c_unicode_is_scalar (uint32_t codePoint);

/**
 * @brief 判断数值是否为 Unicode 非字符。
 * @param codePoint: 待检查的数值。
 * @return 属于 U+FDD0..U+FDEF 或每个平面末尾两个码点时返回 true。
 */
C_API bool c_unicode_is_noncharacter (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode White_Space 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于规范 White_Space 集合时返回 true，否则返回 false。
 */
C_API bool c_unicode_is_whitespace (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Pattern_White_Space 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Pattern_White_Space 集合时返回 true。
 */
C_API bool c_unicode_is_pattern_whitespace (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Bidi_Control 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Bidi_Control 集合时返回 true。
 */
C_API bool c_unicode_is_bidi_control (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Deprecated 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Deprecated 集合时返回 true。
 */
C_API bool c_unicode_is_deprecated (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Logical_Order_Exception 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Logical_Order_Exception 集合时返回 true。
 */
C_API bool c_unicode_is_logical_order_exception (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Prepended_Concatenation_Mark 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Prepended_Concatenation_Mark 集合时返回 true。
 */
C_API bool c_unicode_is_prepended_concatenation_mark (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Hex_Digit 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Hex_Digit 集合时返回 true。
 */
C_API bool c_unicode_is_hex_digit (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Regional_Indicator 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Regional_Indicator 集合时返回 true。
 */
C_API bool c_unicode_is_regional_indicator (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Unified_Ideograph 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Unified_Ideograph 集合时返回 true。
 */
C_API bool c_unicode_is_unified_ideograph (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Radical 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Radical 集合时返回 true。
 */
C_API bool c_unicode_is_radical (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Ideographic 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Ideographic 集合时返回 true。
 */
C_API bool c_unicode_is_ideographic (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Dash 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Dash 集合时返回 true。
 */
C_API bool c_unicode_is_dash (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode ASCII_Hex_Digit 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 ASCII_Hex_Digit 集合时返回 true。
 */
C_API bool c_unicode_is_ascii_hex_digit (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Hyphen 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Hyphen 集合时返回 true。
 */
C_API bool c_unicode_is_hyphen (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Quotation_Mark 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Quotation_Mark 集合时返回 true。
 */
C_API bool c_unicode_is_quotation_mark (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Modifier_Combining_Mark 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Modifier_Combining_Mark 集合时返回 true。
 */
C_API bool c_unicode_is_modifier_combining_mark (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Other_ID_Start 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Other_ID_Start 集合时返回 true。
 */
C_API bool c_unicode_is_other_id_start (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Other_ID_Continue 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Other_ID_Continue 集合时返回 true。
 */
C_API bool c_unicode_is_other_id_continue (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Other_Default_Ignorable_Code_Point 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Other_Default_Ignorable_Code_Point 集合时返回 true。
 */
C_API bool c_unicode_is_other_default_ignorable (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode IDS_Binary_Operator 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 IDS_Binary_Operator 集合时返回 true。
 */
C_API bool c_unicode_is_ids_binary_operator (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode IDS_Trinary_Operator 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 IDS_Trinary_Operator 集合时返回 true。
 */
C_API bool c_unicode_is_ids_trinary_operator (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode IDS_Unary_Operator 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 IDS_Unary_Operator 集合时返回 true。
 */
C_API bool c_unicode_is_ids_unary_operator (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Other_Uppercase 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Other_Uppercase 集合时返回 true。
 */
C_API bool c_unicode_is_other_uppercase (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Other_Lowercase 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Other_Lowercase 集合时返回 true。
 */
C_API bool c_unicode_is_other_lowercase (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Soft_Dotted 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Soft_Dotted 集合时返回 true。
 */
C_API bool c_unicode_is_soft_dotted (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Extended_Pictographic 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Extended_Pictographic 集合时返回 true。
 */
C_API bool c_unicode_is_extended_pictographic (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode ID_Compat_Math_Start 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 ID_Compat_Math_Start 集合时返回 true。
 */
C_API bool c_unicode_is_id_compat_math_start (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode ID_Compat_Math_Continue 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 ID_Compat_Math_Continue 集合时返回 true。
 */
C_API bool c_unicode_is_id_compat_math_continue (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Extender 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Extender 集合时返回 true。
 */
C_API bool c_unicode_is_extender (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Other_Grapheme_Extend 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Other_Grapheme_Extend 集合时返回 true。
 */
C_API bool c_unicode_is_other_grapheme_extend (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Sentence_Terminal 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Sentence_Terminal 集合时返回 true。
 */
C_API bool c_unicode_is_sentence_terminal (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Cc 控制字符类别。
 * @param codePoint: 待检查的码点。
 * @return 位于 U+0000..U+001F 或 U+007F..U+009F 时返回 true。
 */
C_API bool c_unicode_is_control (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Cf 格式字符类别。
 * @param codePoint: 待检查的码点。
 * @return 位于规范 Cf 范围时返回 true。
 */
C_API bool c_unicode_is_format (uint32_t codePoint);

/**
 * @brief 判断码点是否位于 Unicode Private Use Area。
 * @param codePoint: 待检查的码点。
 * @return 位于 BMP、Supplementary Private Use Area-A 或 B 时返回 true。
 */
C_API bool c_unicode_is_private_use (uint32_t codePoint);

/**
 * @brief 获取 Unicode Nd 十进制数字的数值。
 * @param codePoint: 待检查的码点。
 * @param value: 接收 0..9 数值的位置，不可为 NULL。
 * @return 属于 Nd 且 value 有效时返回 true，否则返回 false。
 * @note 范围表固定对应 Unicode 17.0.0。
 */
C_API bool c_unicode_get_digit_value (uint32_t codePoint, uint32_t* value);

/**
 * @brief 判断码点是否为硬换行码点。
 * @param codePoint: 待检查的码点。
 * @return 为 LF、VT、FF、CR、NEL、LINE SEPARATOR 或 PARAGRAPH SEPARATOR 时返回 true。
 */
C_API bool c_unicode_is_line_break (uint32_t codePoint);

/**
 * @brief 判断码点是否为 Unicode 变体选择符。
 * @param codePoint: 待检查的码点。
 * @return 位于 U+FE00..U+FE0F 或 U+E0100..U+E01EF 时返回 true。
 */
C_API bool c_unicode_is_variation_selector (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Join_Control 属性。
 * @param codePoint: 待检查的码点。
 * @return 为 ZERO WIDTH NON-JOINER 或 ZERO WIDTH JOINER 时返回 true。
 */
C_API bool c_unicode_is_join_control (uint32_t codePoint);

/**
 * @brief 判断码点是否属于 Unicode Default_Ignorable_Code_Point 属性。
 * @param codePoint: 待检查的码点。
 * @return 属于 Unicode 17.0.0 Default_Ignorable_Code_Point 集合时返回 true。
 */
C_API bool c_unicode_is_default_ignorable (uint32_t codePoint);

C_END_EXTERN_C

#endif
