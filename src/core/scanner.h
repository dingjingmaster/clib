#ifndef CLIB_SCANNER_H
#define CLIB_SCANNER_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CScanner CScanner;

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
C_API int       c_scanner_next (CScanner* scanner, CScannerToken* token);
C_API bool      c_scanner_is_finished (const CScanner* scanner);

C_END_EXTERN_C

#endif
