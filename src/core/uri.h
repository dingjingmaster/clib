#ifndef CLIB_URI_H
#define CLIB_URI_H

#include <clib/macro.h>
#include <clib/quark.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_URI_ERROR_FAILED = 1,
    C_URI_ERROR_BAD_SCHEME,
    C_URI_ERROR_BAD_HOST,
    C_URI_ERROR_BAD_PORT,
    C_URI_ERROR_BAD_USER,
    C_URI_ERROR_BAD_PASSWORD,
    C_URI_ERROR_BAD_QUERY,
    C_URI_ERROR_BAD_FRAGMENT
} CUriError;

C_API CQuark c_uri_error_quark (void);

typedef struct _CUri              CUri;
typedef struct _CUriObject        CUriObject;
typedef struct _CUriQueryIterator CUriQueryIterator;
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

typedef struct
{
    CStringView userInfo;
    CStringView host;
    uint16_t    port;
    bool        hasUserInfo;
    bool        hasPort;
} CUriAuthority;

typedef enum
{
    C_URI_COMPONENT_SCHEME,
    C_URI_COMPONENT_AUTHORITY,
    C_URI_COMPONENT_PATH,
    C_URI_COMPONENT_QUERY,
    C_URI_COMPONENT_FRAGMENT
} CUriComponent;

/** @brief URI 构造/连接选项；默认模式要求组件已经是合法 URI 字节。 */
typedef enum
{
    C_URI_FLAGS_NONE = 0,
    C_URI_FLAGS_ENCODED = 1u << 0,
    C_URI_FLAGS_NON_DNS = 1u << 1,
    C_URI_FLAGS_ENCODED_PATH = 1u << 2,
    C_URI_FLAGS_ENCODED_QUERY = 1u << 3,
    C_URI_FLAGS_SCHEME_NORMALIZE = 1u << 4
} CUriFlags;

/** @brief 创建拥有型 URI 对象；对象复制输入文本并拥有全部组件存储。 */
C_API CUriObject* c_uri_object_new (CStringView text, size_t* errorOffset);
/** @brief 复制 URI 对象。 */
C_API CUriObject* c_uri_object_copy (const CUriObject* uri);
C_API CUriObject* c_uri_object_ref (CUriObject* uri);
C_API void        c_uri_object_unref (CUriObject* uri);
/** @brief 释放 URI 对象。 */
C_API void c_uri_object_free (CUriObject* uri);
/** @brief 获取对象的借用组件视图。 */
C_API int c_uri_object_get (const CUriObject* uri, CUriComponent component, CStringView* value, bool* present);
/** @brief 获取对象的完整组件快照。 */
C_API int c_uri_object_get_view (const CUriObject* uri, const CUri** view);
C_API CUriFlags c_uri_object_get_flags (const CUriObject* uri);
C_API int c_uri_object_get_scheme (const CUriObject* uri, CStringView* scheme, bool* present);
C_API int c_uri_object_get_host (const CUriObject* uri, CStringView* host, bool* present);
C_API int c_uri_object_get_port (const CUriObject* uri, int defaultPort);
C_API int c_uri_object_get_path (const CUriObject* uri, CStringView* path, bool* present);
C_API int c_uri_object_get_query (const CUriObject* uri, CStringView* query, bool* present);
C_API int c_uri_object_get_fragment (const CUriObject* uri, CStringView* fragment, bool* present);
C_API int c_uri_object_get_authority (const CUriObject* uri, CUriAuthority* authority);
C_API int c_uri_object_get_userinfo (const CUriObject* uri, CStringView* userInfo, bool* present);
C_API int c_uri_object_get_user (const CUriObject* uri, CStringView* user, bool* present);
C_API int c_uri_object_get_password (const CUriObject* uri, CStringView* password, bool* present);
C_API int c_uri_object_get_auth_params (const CUriObject* uri, CStringView* params, bool* present);
C_API int c_uri_object_dup_component (const CUriObject* uri, CUriComponent component, char** value, size_t* size);
C_API int c_uri_object_dup_host (const CUriObject* uri, char** host, size_t* size);
C_API int c_uri_object_dup_user (const CUriObject* uri, char** user, size_t* size);
C_API int c_uri_object_dup_password (const CUriObject* uri, char** password, size_t* size);
C_API int c_uri_object_dup_auth_params (const CUriObject* uri, char** params, size_t* size);
/** @brief 将 URI 对象序列化为拥有型字符串。 */
C_API int c_uri_object_to_string (const CUriObject* uri, char** result, size_t* size);
/** @brief 将 reference 按 RFC 3986 基础路径规则解析到 base 上。 */
C_API CUriObject* c_uri_object_resolve (const CUriObject* base, CStringView reference, size_t* errorOffset);
C_API CUriObject* c_uri_build (CUriFlags flags, CStringView scheme, CStringView userInfo, CStringView host, int port,
                               CStringView path, CStringView query, CStringView fragment);
C_API CUriObject* c_uri_join (CUriFlags flags, CStringView scheme, CStringView userInfo, CStringView host, int port,
                              CStringView path, CStringView query, CStringView fragment);
C_API int c_uri_join_to_string (CUriFlags flags, CStringView scheme, CStringView userInfo, CStringView host, int port,
                                CStringView path, CStringView query, CStringView fragment, char** result,
                                size_t* size);
C_API int c_uri_split (CStringView text, CUriFlags flags, char** scheme, char** userInfo, char** host, int* port,
                       char** path, char** query, char** fragment, size_t* errorOffset);
C_API int c_uri_resolve_relative_to_string (CStringView base, CStringView reference, char** result, size_t* size,
                                            size_t* errorOffset);
C_API CUriQueryIterator* c_uri_query_iterator_new (const CUriObject* uri);
C_API void               c_uri_query_iterator_free (CUriQueryIterator* iterator);
C_API int c_uri_query_iterator_next (CUriQueryIterator* iterator, CStringView* key, CStringView* value, bool* hasValue,
                                     bool* hasParameter);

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
C_API int c_uri_unescape_string (CStringView text, char** result, size_t* size);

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
C_API int c_uri_escape_string (CStringView text, char** result, size_t* size);

C_END_EXTERN_C

#endif
