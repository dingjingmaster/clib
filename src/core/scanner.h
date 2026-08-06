#ifndef CLIB_SCANNER_H
#define CLIB_SCANNER_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CScanner CScanner;
typedef void (*CScannerSymbolFunc) (CStringView name, int64_t value, void* userData);

typedef enum
{
    C_SCANNER_TOKEN_EOF,
    C_SCANNER_TOKEN_ERROR,
    C_SCANNER_TOKEN_IDENTIFIER,
    C_SCANNER_TOKEN_INTEGER,
    C_SCANNER_TOKEN_FLOAT,
    C_SCANNER_TOKEN_STRING,
    C_SCANNER_TOKEN_CHARACTER,
    C_SCANNER_TOKEN_SYMBOL
} CScannerTokenType;

typedef enum
{
    C_SCANNER_ERROR_NONE,
    C_SCANNER_ERROR_INVALID_UTF8,
    C_SCANNER_ERROR_UNEXPECTED_EOF,
    C_SCANNER_ERROR_INVALID_ESCAPE,
    C_SCANNER_ERROR_INVALID_NUMBER,
    C_SCANNER_ERROR_NUMBER_OVERFLOW
} CScannerError;

typedef struct _CScannerToken CScannerToken;
struct _CScannerToken
{
    CScannerTokenType type;
    CStringView       text;
    size_t            startOffset;
    size_t            endOffset;
    size_t            line;
    size_t            column;
    int64_t           integerValue;
    double            floatValue;
    uint32_t          characterValue;
    int64_t           symbolValue;
    CScannerError     error;
};

C_API CScanner* c_scanner_new (CStringView input);
C_API void      c_scanner_free (CScanner* scanner);
C_API int       c_scanner_add_symbol (CScanner* scanner, CStringView name, int64_t value);
C_API int       c_scanner_remove_symbol (CScanner* scanner, CStringView name);
/** @brief 在指定符号作用域中增加或更新符号，不改变当前 scope。 */
C_API int c_scanner_scope_add_symbol (CScanner* scanner, uint32_t scope, CStringView name, int64_t value);
/** @brief 从指定符号作用域删除符号，不改变当前 scope。 */
C_API int c_scanner_scope_remove_symbol (CScanner* scanner, uint32_t scope, CStringView name);
/** @brief 设置当前符号作用域；previousScope 可为 NULL。 */
C_API int c_scanner_set_scope (CScanner* scanner, uint32_t scope, uint32_t* previousScope);
/** @brief 查询当前符号作用域；scanner 为 NULL 时返回 0。 */
C_API uint32_t c_scanner_get_scope (const CScanner* scanner);
/** @brief 设置当前非 0 scope 未命中符号时是否回退查询 scope 0；默认关闭。 */
C_API int c_scanner_set_scope_0_fallback (CScanner* scanner, bool fallback);
/** @brief 查询已注册符号值；未命中返回 ENOENT 且不修改 value。 */
C_API int c_scanner_lookup_symbol (const CScanner* scanner, CStringView name, int64_t* value);
/** @brief 查询指定符号作用域中的已注册符号值；未命中返回 ENOENT 且不修改 value。 */
C_API int c_scanner_scope_lookup_symbol (const CScanner* scanner, uint32_t scope, CStringView name, int64_t* value);
/** @brief 遍历指定符号作用域中的符号；回调收到借用名称视图和符号值。 */
C_API int c_scanner_scope_foreach_symbol (const CScanner* scanner, uint32_t scope, CScannerSymbolFunc func,
                                          void* userData);
/** @brief 设置是否跳过单行和块注释；默认启用。 */
C_API int c_scanner_set_skip_comments (CScanner* scanner, bool skipComments);
/** @brief 设置是否跳过 `#` 单行注释。 */
C_API int c_scanner_set_skip_single_comments (CScanner* scanner, bool skipComments);
/** @brief 设置是否跳过 `//` C++ 风格单行注释；默认关闭。 */
C_API int c_scanner_set_skip_cpp_comments (CScanner* scanner, bool skipComments);
/** @brief 设置是否跳过块注释。 */
C_API int c_scanner_set_skip_multi_comments (CScanner* scanner, bool skipComments);
/** @brief 设置是否识别二进制、八进制和十六进制整数。 */
C_API int c_scanner_set_number_bases (CScanner* scanner, bool scanBinary, bool scanOctal, bool scanHexadecimal);
/** @brief 设置是否识别 `$` 前缀十六进制整数；默认关闭。 */
C_API int c_scanner_set_scan_hex_dollar (CScanner* scanner, bool scanHexDollar);
/** @brief 设置标识符中是否允许连字符；默认允许。 */
C_API int c_scanner_set_identifier_dash (CScanner* scanner, bool allowDash);
/** @brief 设置符号表匹配是否区分 ASCII 大小写；默认区分。 */
C_API int c_scanner_set_case_sensitive_symbols (CScanner* scanner, bool caseSensitive);
/** @brief 设置是否跳过空白字符；默认跳过。 */
C_API int c_scanner_set_skip_whitespace (CScanner* scanner, bool skipWhitespace);
/** @brief 设置跳过空白时使用的字节集合；默认为空格、制表、回车和换行。 */
C_API int c_scanner_set_skip_characters (CScanner* scanner, CStringView characters);
/** @brief 设置是否扫描浮点数；默认启用。 */
C_API int c_scanner_set_scan_float (CScanner* scanner, bool scanFloat);
/** @brief 设置是否将整数返回为浮点 token；默认关闭。 */
C_API int c_scanner_set_integer_as_float (CScanner* scanner, bool integerAsFloat);
/** @brief 设置是否识别单引号和双引号字符串；默认均启用。 */
C_API int c_scanner_set_scan_strings (CScanner* scanner, bool scanSingle, bool scanDouble);
/** @brief 设置是否扫描标识符；默认启用。 */
C_API int c_scanner_set_scan_identifier (CScanner* scanner, bool scanIdentifier);
/** @brief 设置是否将标识符返回为字符串 token；默认关闭。 */
C_API int c_scanner_set_identifier_as_string (CScanner* scanner, bool identifierAsString);
/** @brief 设置是否匹配符号表；默认启用。 */
C_API int c_scanner_set_scan_symbols (CScanner* scanner, bool scanSymbols);
/** @brief 设置是否扫描反斜杠字符转义；默认启用。 */
C_API int  c_scanner_set_scan_character (CScanner* scanner, bool scanCharacter);
C_API int  c_scanner_next (CScanner* scanner, CScannerToken* token);
C_API int  c_scanner_peek (const CScanner* scanner, CScannerToken* token);
C_API bool c_scanner_is_finished (const CScanner* scanner);
/** @brief 查询当前扫描游标；offset/line/column 输出参数均可为 NULL。 */
C_API int c_scanner_get_position (const CScanner* scanner, size_t* offset, size_t* line, size_t* column);

C_END_EXTERN_C

#endif
