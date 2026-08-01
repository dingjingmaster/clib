#ifndef CLIB_UTF8_H
#define CLIB_UTF8_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 判断字节视图是否为有效 UTF-8。
 * @param text: 待检查的 UTF-8 字节视图。
 * @return 全部字节组成有效 UTF-8 时返回 true，否则返回 false。
 */
C_API bool c_utf8_validate (CStringView text);

/**
 * @brief 校验 UTF-8 并报告首个错误偏移。
 * @param text: 待检查的 UTF-8 字节视图。
 * @param errorOffset: 接收首个非法字节偏移；成功时写入 text.size，不可为 NULL。
 * @return 全部字节有效时返回 0；参数无效或编码无效返回 -1 并设置 errno。
 */
C_API int c_utf8_validate_with_error (CStringView text, size_t* errorOffset);

/**
 * @brief 解码字节视图开头的一个 UTF-8 码点。
 * @param text: 以一个完整 UTF-8 码点开头的字节视图。
 * @param codePoint: 接收 Unicode 码点的位置，不可为 NULL。
 * @param width: 接收该码点占用字节数的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或编码无效返回 -1 并设置 errno。
 */
C_API int c_utf8_decode (CStringView text, uint32_t* codePoint, size_t* width);

/**
 * @brief 将一个 Unicode 码点编码为 UTF-8。
 * @param codePoint: 待编码的 Unicode 码点，不得为代理项或大于 U+10FFFF。
 * @param buffer: 接收 UTF-8 字节的位置，不可为 NULL。
 * @param capacity: 缓冲区容量，至少为编码结果所需字节数。
 * @param width: 接收编码结果字节数的位置，不可为 NULL。
 * @return 成功返回 0；码点无效、参数无效或容量不足返回 -1 并设置 errno。
 */
C_API int c_utf8_encode (uint32_t codePoint, char* buffer, size_t capacity, size_t* width);

/**
 * @brief 统计 UTF-8 字节视图中的 Unicode 码点数量。
 * @param text: 待检查的完整 UTF-8 字节视图。
 * @param count: 接收码点数量的位置，不可为 NULL。
 * @return 成功返回 0；编码或参数无效返回 -1 并设置 errno。
 */
C_API int c_utf8_count (CStringView text, size_t* count);

/**
 * @brief 从指定字节偏移解码下一个 UTF-8 码点。
 * @param text: 完整 UTF-8 字节视图。
 * @param offset: 当前码点的字节偏移，必须小于 text.size。
 * @param nextOffset: 接收下一个码点偏移的位置，不可为 NULL。
 * @param codePoint: 接收当前 Unicode 码点的位置，不可为 NULL。
 * @return 成功返回 0；偏移越界、编码无效或参数无效返回 -1 并设置 errno。
 */
C_API int c_utf8_next (CStringView text, size_t offset, size_t* nextOffset, uint32_t* codePoint);

/**
 * @brief 从指定结束偏移向前解码一个 UTF-8 码点。
 * @param text: 完整 UTF-8 字节视图。
 * @param offset: 码点之后的结束偏移，必须大于 0 且不超过 text.size。
 * @param previousOffset: 接收当前码点起始偏移的位置，不可为 NULL。
 * @param codePoint: 接收当前 Unicode 码点的位置，不可为 NULL。
 * @return 成功返回 0；偏移越界、编码无效或参数无效返回 -1 并设置 errno。
 */
C_API int c_utf8_previous (CStringView text, size_t offset, size_t* previousOffset, uint32_t* codePoint);

/**
 * @brief 获取从指定偏移开始的下一个 UTF-8 Extended Grapheme Cluster 结束偏移。
 * @param text: 完整 UTF-8 字节视图。
 * @param offset: 字素簇起始字节偏移，必须小于 text.size。
 * @param nextOffset: 接收下一个字素簇结束偏移的位置，不可为 NULL。
 * @return 成功返回 0；偏移越界、编码无效或参数无效返回 -1 并设置 errno。
 * @note 覆盖 UAX #29 的 CRLF、控制符、Hangul、Extend/ZWJ、SpacingMark、Prepend、
 *       Extended_Pictographic ZWJ 和 Regional Indicator 规则；GB9c 留待后续数据切片。
 */
C_API int c_utf8_grapheme_next (CStringView text, size_t offset, size_t* nextOffset);

C_END_EXTERN_C

#endif
