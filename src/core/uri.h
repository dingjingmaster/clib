#ifndef CLIB_URI_H
#define CLIB_URI_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CUri CUri;
struct _CUri
{
    CStringView scheme;
    CStringView authority;
    CStringView path;
    CStringView query;
    CStringView fragment;
    bool        hasScheme;
    bool        hasAuthority;
    bool        hasQuery;
    bool        hasFragment;
};

/**
 * @brief 解析 RFC 3986 通用 URI reference 组件。
 * @param text: 完整 URI 或 relative-reference 字节视图。
 * @param uri: 接收输入视图内组件切片的位置，不可为 NULL。
 * @param errorOffset: 接收非法字节偏移的位置，不可为 NULL；成功时写入 text.size。
 * @return 成功返回 0；参数无效或 URI 通用语法无效时返回 -1 并设置 errno。
 * @note 不分配内存，不解析 scheme-specific 语义，也不执行网络访问。
 */
C_API int c_uri_parse (CStringView text, CUri* uri, size_t* errorOffset);

/**
 * @brief 将 URI 组件重新组合为拥有型字符串。
 * @param uri: 已填充的 URI 组件，不可为 NULL。
 * @param result: 接收 c_free() 释放的 NUL 终止字符串，不可为 NULL。
 * @param size: 接收不含 NUL 的字节数，不可为 NULL。
 * @return 成功返回 0；参数无效或长度溢出时返回 -1。
 * @note 组件按原始字节拼接，不执行规范化或 percent 编码。
 */
C_API int c_uri_to_string (const CUri* uri, char** result, size_t* size);

/**
 * @brief 解码 URI percent-encoded 字节视图。
 * @param text: 待解码视图。
 * @param buffer: 接收结果的位置；容量查询时可以为 NULL。
 * @param capacity: 输出缓冲区容量。
 * @param required: 接收所需字节数的位置，不可为 NULL。
 * @return 成功返回 0；参数无效、percent 编码无效或容量不足时返回 -1 并设置 errno。
 */
C_API int c_uri_percent_decode (CStringView text, char* buffer, size_t capacity, size_t* required);

/**
 * @brief 将字节视图编码为 URI percent-encoded 形式。
 * @param text: 待编码字节视图。
 * @param buffer: 接收结果的位置；容量查询时可以为 NULL。
 * @param capacity: 输出缓冲区容量。
 * @param required: 接收所需字节数的位置，不可为 NULL。
 * @return 成功返回 0；参数无效、长度溢出或容量不足时返回 -1 并设置 errno。
 * @note 仅保留 RFC 3986 unreserved 字节，其余字节编码为大写十六进制。
 */
C_API int c_uri_percent_encode (CStringView text, char* buffer, size_t capacity, size_t* required);

C_END_EXTERN_C

#endif
