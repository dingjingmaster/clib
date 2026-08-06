#include "scanner.h"

#include <clib/ascii.h>
#include <clib/memory.h>
#include <clib/utf8.h>

#include <errno.h>
#include <limits.h>
#include <string.h>

struct _CScanner
{
    CStringView input;
    size_t      offset;
    size_t      line;
    size_t      column;
    bool        finished;
    bool        skipSingleComments;
    bool        skipCppComments;
    bool        skipMultiComments;
    bool        scanBinary;
    bool        scanOctal;
    bool        scanHexadecimal;
    bool        scanHexDollar;
    bool        identifierDash;
    bool        caseSensitiveSymbols;
    bool        skipWhitespace;
    bool        scanFloat;
    bool        integerAsFloat;
    bool        scanStringSingle;
    bool        scanStringDouble;
    bool        scanIdentifier;
    bool        identifierAsString;
    bool        scanSymbols;
    bool        scanCharacter;
    bool        scope0Fallback;
    bool        skipCharacters[256];
    uint32_t    scope;
    struct
    {
        char*    name;
        size_t   size;
        int64_t  value;
        uint32_t scope;
    }*     symbols;
    size_t symbolCount;
};

static bool c_scanner_ascii_identifier_first (unsigned char value)
{
    return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') || value == '_';
}

static bool c_scanner_ascii_identifier_nth (unsigned char value)
{
    return c_scanner_ascii_identifier_first (value) || (value >= '0' && value <= '9') || value == '-';
}

static bool c_scanner_symbol_equal (const CScanner* scanner, CStringView text, const char* symbol, size_t symbolSize)
{
    size_t index;

    if (text.size != symbolSize)
        return false;
    for (index = 0; index < text.size; ++index) {
        unsigned char left = (unsigned char)text.data[index];
        unsigned char right = (unsigned char)symbol[index];
        if (!scanner->caseSensitiveSymbols && left >= 'A' && left <= 'Z')
            left = (unsigned char)(left - 'A' + 'a');
        if (!scanner->caseSensitiveSymbols && right >= 'A' && right <= 'Z')
            right = (unsigned char)(right - 'A' + 'a');
        if (left != right)
            return false;
    }
    return true;
}

static bool c_scanner_find_symbol_in_scope (const CScanner* scanner, uint32_t scope, CStringView name, int64_t* value)
{
    size_t index;

    for (index = 0; index != scanner->symbolCount; ++index)
        if (scanner->symbols[index].scope == scope &&
            c_scanner_symbol_equal (scanner, name, scanner->symbols[index].name, scanner->symbols[index].size)) {
            *value = scanner->symbols[index].value;
            return true;
        }
    return false;
}

static bool c_scanner_find_symbol (const CScanner* scanner, uint32_t scope, CStringView name, int64_t* value)
{
    if (c_scanner_find_symbol_in_scope (scanner, scope, name, value))
        return true;
    return scope != 0 && scanner->scope0Fallback && c_scanner_find_symbol_in_scope (scanner, 0, name, value);
}

static void c_scanner_advance (CScanner* scanner, size_t end)
{
    while (scanner->offset < end) {
        if (scanner->input.data[scanner->offset++] == '\n') {
            ++scanner->line;
            scanner->column = 1;
        } else {
            ++scanner->column;
        }
    }
}

static void c_scanner_token_clear (CScannerToken* token)
{
    memset (token, 0, sizeof (*token));
    token->type = C_SCANNER_TOKEN_ERROR;
}

static int c_scanner_set_error (CScanner* scanner, CScannerToken* token, size_t start, CScannerError error)
{
    token->type = C_SCANNER_TOKEN_ERROR;
    token->startOffset = start;
    token->endOffset = scanner->offset;
    token->line = scanner->line;
    token->column = scanner->column;
    token->error = error;
    scanner->finished = true;
    errno = (error == C_SCANNER_ERROR_INVALID_UTF8) ? EILSEQ : EINVAL;
    return -1;
}

static bool c_scanner_escape (unsigned char value)
{
    return value == 'n' || value == 'r' || value == 't' || value == '\\' || value == '\'' || value == '"' ||
           value == 'x';
}

static int c_scanner_skip (CScanner* scanner)
{
    for (;;) {
        while (scanner->skipWhitespace && scanner->offset < scanner->input.size) {
            unsigned char value = (unsigned char)scanner->input.data[scanner->offset];
            if (!scanner->skipCharacters[value]) {
                break;
            }
            c_scanner_advance (scanner, scanner->offset + 1);
        }
        if (scanner->skipSingleComments && scanner->offset < scanner->input.size &&
            scanner->input.data[scanner->offset] == '#') {
            while (scanner->offset < scanner->input.size && scanner->input.data[scanner->offset] != '\n') {
                c_scanner_advance (scanner, scanner->offset + 1);
            }
            continue;
        }
        if (scanner->skipCppComments && scanner->offset + 1 < scanner->input.size &&
            scanner->input.data[scanner->offset] == '/' && scanner->input.data[scanner->offset + 1] == '/') {
            c_scanner_advance (scanner, scanner->offset + 2);
            while (scanner->offset < scanner->input.size && scanner->input.data[scanner->offset] != '\n')
                c_scanner_advance (scanner, scanner->offset + 1);
            continue;
        }
        if (scanner->skipMultiComments && scanner->offset + 1 < scanner->input.size &&
            scanner->input.data[scanner->offset] == '/' && scanner->input.data[scanner->offset + 1] == '*') {
            size_t start = scanner->offset;
            c_scanner_advance (scanner, scanner->offset + 2);
            while (scanner->offset + 1 < scanner->input.size &&
                   !(scanner->input.data[scanner->offset] == '*' && scanner->input.data[scanner->offset + 1] == '/')) {
                c_scanner_advance (scanner, scanner->offset + 1);
            }
            if (scanner->offset + 1 >= scanner->input.size) {
                errno = EINVAL;
                (void)start;
                return -1;
            }
            c_scanner_advance (scanner, scanner->offset + 2);
            continue;
        }
        return 0;
    }
}

CScanner* c_scanner_new (CStringView input)
{
    CScanner* scanner;
    if (input.data == NULL && input.size != 0) {
        errno = EINVAL;
        return NULL;
    }
    scanner = c_calloc (1, sizeof (*scanner));
    if (scanner == NULL) {
        return NULL;
    }
    scanner->input = input;
    scanner->line = 1;
    scanner->column = 1;
    scanner->skipSingleComments = true;
    scanner->skipCppComments = false;
    scanner->skipMultiComments = true;
    scanner->scanBinary = true;
    scanner->scanOctal = true;
    scanner->scanHexadecimal = true;
    scanner->scanHexDollar = false;
    scanner->identifierDash = true;
    scanner->caseSensitiveSymbols = true;
    scanner->skipWhitespace = true;
    scanner->scanFloat = true;
    scanner->integerAsFloat = false;
    scanner->scanStringSingle = true;
    scanner->scanStringDouble = true;
    scanner->scanIdentifier = true;
    scanner->identifierAsString = false;
    scanner->scanSymbols = true;
    scanner->scanCharacter = true;
    scanner->skipCharacters[(unsigned char)' '] = true;
    scanner->skipCharacters[(unsigned char)'\t'] = true;
    scanner->skipCharacters[(unsigned char)'\r'] = true;
    scanner->skipCharacters[(unsigned char)'\n'] = true;
    return scanner;
}

void c_scanner_free (CScanner* scanner)
{
    size_t index;
    if (scanner != NULL) {
        for (index = 0; index != scanner->symbolCount; ++index)
            c_free (scanner->symbols[index].name);
        c_free (scanner->symbols);
        c_free (scanner);
    }
}

int c_scanner_scope_add_symbol (CScanner* scanner, uint32_t scope, CStringView name, int64_t value)
{
    char*  symbolName;
    void*  symbols;
    size_t index;

    if (scanner == NULL || (name.data == NULL && name.size != 0) || name.size == 0) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index != scanner->symbolCount; ++index)
        if (scanner->symbols[index].scope == scope && scanner->symbols[index].size == name.size &&
            memcmp (scanner->symbols[index].name, name.data, name.size) == 0) {
            scanner->symbols[index].value = value;
            return 0;
        }
    symbolName = c_malloc (name.size + 1);
    if (symbolName == NULL)
        return -1;
    memcpy (symbolName, name.data, name.size);
    symbolName[name.size] = '\0';
    symbols = c_realloc_array (scanner->symbols, scanner->symbolCount + 1, sizeof (*scanner->symbols));
    if (symbols == NULL) {
        c_free (symbolName);
        return -1;
    }
    scanner->symbols = symbols;
    scanner->symbols[scanner->symbolCount].name = symbolName;
    scanner->symbols[scanner->symbolCount].size = name.size;
    scanner->symbols[scanner->symbolCount].value = value;
    scanner->symbols[scanner->symbolCount].scope = scope;
    ++scanner->symbolCount;
    return 0;
}

int c_scanner_add_symbol (CScanner* scanner, CStringView name, int64_t value)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_scanner_scope_add_symbol (scanner, scanner->scope, name, value);
}

int c_scanner_scope_remove_symbol (CScanner* scanner, uint32_t scope, CStringView name)
{
    size_t index;

    if (scanner == NULL || (name.data == NULL && name.size != 0) || name.size == 0) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index != scanner->symbolCount; ++index) {
        if (scanner->symbols[index].scope == scope && scanner->symbols[index].size == name.size &&
            memcmp (scanner->symbols[index].name, name.data, name.size) == 0) {
            c_free (scanner->symbols[index].name);
            if (index + 1 < scanner->symbolCount)
                memmove (&scanner->symbols[index], &scanner->symbols[index + 1],
                         (scanner->symbolCount - index - 1) * sizeof (*scanner->symbols));
            --scanner->symbolCount;
            return 0;
        }
    }
    errno = ENOENT;
    return -1;
}

int c_scanner_remove_symbol (CScanner* scanner, CStringView name)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_scanner_scope_remove_symbol (scanner, scanner->scope, name);
}

int c_scanner_set_scope (CScanner* scanner, uint32_t scope, uint32_t* previousScope)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (previousScope != NULL)
        *previousScope = scanner->scope;
    scanner->scope = scope;
    return 0;
}

uint32_t c_scanner_get_scope (const CScanner* scanner)
{
    return scanner == NULL ? 0 : scanner->scope;
}

int c_scanner_set_scope_0_fallback (CScanner* scanner, bool fallback)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->scope0Fallback = fallback;
    return 0;
}

int c_scanner_scope_lookup_symbol (const CScanner* scanner, uint32_t scope, CStringView name, int64_t* value)
{
    if (scanner == NULL || value == NULL || !c_utf8_validate (name)) {
        errno = EINVAL;
        return -1;
    }
    if (c_scanner_find_symbol_in_scope (scanner, scope, name, value))
        return 0;
    errno = ENOENT;
    return -1;
}

int c_scanner_lookup_symbol (const CScanner* scanner, CStringView name, int64_t* value)
{
    if (scanner == NULL || value == NULL || !c_utf8_validate (name)) {
        errno = EINVAL;
        return -1;
    }
    if (c_scanner_find_symbol (scanner, scanner->scope, name, value))
        return 0;
    errno = ENOENT;
    return -1;
}

int c_scanner_scope_foreach_symbol (const CScanner* scanner, uint32_t scope, CScannerSymbolFunc func, void* userData)
{
    size_t index;

    if (scanner == NULL || func == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index != scanner->symbolCount; ++index) {
        if (scanner->symbols[index].scope == scope) {
            CStringView name = {scanner->symbols[index].name, scanner->symbols[index].size};
            func (name, scanner->symbols[index].value, userData);
        }
    }
    return 0;
}

int c_scanner_set_skip_comments (CScanner* scanner, bool skipComments)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->skipSingleComments = skipComments;
    scanner->skipCppComments = skipComments;
    scanner->skipMultiComments = skipComments;
    return 0;
}

int c_scanner_set_skip_single_comments (CScanner* scanner, bool skipComments)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->skipSingleComments = skipComments;
    return 0;
}

int c_scanner_set_skip_cpp_comments (CScanner* scanner, bool skipComments)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->skipCppComments = skipComments;
    return 0;
}

int c_scanner_set_skip_multi_comments (CScanner* scanner, bool skipComments)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->skipMultiComments = skipComments;
    return 0;
}

int c_scanner_set_number_bases (CScanner* scanner, bool scanBinary, bool scanOctal, bool scanHexadecimal)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->scanBinary = scanBinary;
    scanner->scanOctal = scanOctal;
    scanner->scanHexadecimal = scanHexadecimal;
    return 0;
}

int c_scanner_set_scan_hex_dollar (CScanner* scanner, bool scanHexDollar)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->scanHexDollar = scanHexDollar;
    return 0;
}

int c_scanner_set_identifier_dash (CScanner* scanner, bool allowDash)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->identifierDash = allowDash;
    return 0;
}

int c_scanner_set_case_sensitive_symbols (CScanner* scanner, bool caseSensitive)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->caseSensitiveSymbols = caseSensitive;
    return 0;
}

int c_scanner_set_skip_whitespace (CScanner* scanner, bool skipWhitespace)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->skipWhitespace = skipWhitespace;
    return 0;
}

int c_scanner_set_skip_characters (CScanner* scanner, CStringView characters)
{
    size_t index;

    if (scanner == NULL || (characters.data == NULL && characters.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    memset (scanner->skipCharacters, 0, sizeof (scanner->skipCharacters));
    for (index = 0; index != characters.size; ++index)
        scanner->skipCharacters[(unsigned char)characters.data[index]] = true;
    return 0;
}

int c_scanner_set_scan_float (CScanner* scanner, bool scanFloat)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->scanFloat = scanFloat;
    return 0;
}

int c_scanner_set_integer_as_float (CScanner* scanner, bool integerAsFloat)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->integerAsFloat = integerAsFloat;
    return 0;
}

int c_scanner_set_scan_strings (CScanner* scanner, bool scanSingle, bool scanDouble)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->scanStringSingle = scanSingle;
    scanner->scanStringDouble = scanDouble;
    return 0;
}

int c_scanner_set_scan_identifier (CScanner* scanner, bool scanIdentifier)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->scanIdentifier = scanIdentifier;
    return 0;
}

int c_scanner_set_identifier_as_string (CScanner* scanner, bool identifierAsString)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->identifierAsString = identifierAsString;
    return 0;
}

int c_scanner_set_scan_symbols (CScanner* scanner, bool scanSymbols)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->scanSymbols = scanSymbols;
    return 0;
}

int c_scanner_set_scan_character (CScanner* scanner, bool scanCharacter)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    scanner->scanCharacter = scanCharacter;
    return 0;
}

bool c_scanner_is_finished (const CScanner* scanner)
{
    return scanner != NULL && scanner->finished;
}

int c_scanner_get_position (const CScanner* scanner, size_t* offset, size_t* line, size_t* column)
{
    if (scanner == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset != NULL)
        *offset = scanner->offset;
    if (line != NULL)
        *line = scanner->line;
    if (column != NULL)
        *column = scanner->column;
    return 0;
}

int c_scanner_peek (const CScanner* scanner, CScannerToken* token)
{
    CScanner copy;

    if (scanner == NULL || token == NULL) {
        errno = EINVAL;
        return -1;
    }
    copy = *scanner;
    return c_scanner_next (&copy, token);
}

int c_scanner_next (CScanner* scanner, CScannerToken* token)
{
    size_t   start;
    size_t   end;
    size_t   consumed;
    uint32_t codePoint;
    uint32_t escaped;
    int64_t  integerValue;
    double   floatValue;
    bool     isFloat;
    int      numberBase;
    size_t   numberParseStart;

    if (scanner == NULL || token == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_scanner_token_clear (token);
    if (scanner->finished) {
        token->type = C_SCANNER_TOKEN_EOF;
        token->startOffset = scanner->offset;
        token->endOffset = scanner->offset;
        token->line = scanner->line;
        token->column = scanner->column;
        return 0;
    }
    if (c_scanner_skip (scanner) != 0) {
        token->line = scanner->line;
        token->column = scanner->column;
        scanner->finished = true;
        return c_scanner_set_error (scanner, token, scanner->offset, C_SCANNER_ERROR_UNEXPECTED_EOF);
    }
    start = scanner->offset;
    token->line = scanner->line;
    token->column = scanner->column;
    if (start == scanner->input.size) {
        scanner->finished = true;
        token->type = C_SCANNER_TOKEN_EOF;
        token->startOffset = start;
        token->endOffset = start;
        return 0;
    }
    if (c_utf8_next (scanner->input, start, &end, &codePoint) != 0) {
        return c_scanner_set_error (scanner, token, start, C_SCANNER_ERROR_INVALID_UTF8);
    }
    if (scanner->scanIdentifier &&
        (c_scanner_ascii_identifier_first ((unsigned char)scanner->input.data[start]) || codePoint >= 0x80)) {
        c_scanner_advance (scanner, end);
        while (scanner->offset < scanner->input.size) {
            if (c_utf8_next (scanner->input, scanner->offset, &end, &codePoint) != 0) {
                return c_scanner_set_error (scanner, token, scanner->offset, C_SCANNER_ERROR_INVALID_UTF8);
            }
            if (end - scanner->offset != 1 ||
                (!scanner->identifierDash && scanner->input.data[scanner->offset] == '-') ||
                !c_scanner_ascii_identifier_nth ((unsigned char)scanner->input.data[scanner->offset])) {
                if (codePoint < 0x80) {
                    break;
                }
            }
            c_scanner_advance (scanner, end);
        }
        token->type = scanner->identifierAsString ? C_SCANNER_TOKEN_STRING : C_SCANNER_TOKEN_IDENTIFIER;
        token->text = (CStringView){scanner->input.data + start, scanner->offset - start};
        token->startOffset = start;
        token->endOffset = scanner->offset;
        if (scanner->scanSymbols && !scanner->identifierAsString &&
            c_scanner_find_symbol (scanner, scanner->scope, token->text, &token->symbolValue))
            token->type = C_SCANNER_TOKEN_SYMBOL;
        return 0;
    }
    if ((scanner->input.data[start] >= '0' && scanner->input.data[start] <= '9') ||
        (scanner->scanFloat && scanner->input.data[start] == '.') ||
        (scanner->scanHexDollar && scanner->input.data[start] == '$' && start + 1 < scanner->input.size)) {
        end = start;
        isFloat = false;
        numberBase = 10;
        numberParseStart = start;
        if (scanner->input.data[start] == '$' && scanner->scanHexDollar) {
            numberBase = 16;
            numberParseStart = start + 1;
            end = start + 1;
            while (end < scanner->input.size && ((scanner->input.data[end] >= '0' && scanner->input.data[end] <= '9') ||
                                                 (scanner->input.data[end] >= 'a' && scanner->input.data[end] <= 'f') ||
                                                 (scanner->input.data[end] >= 'A' && scanner->input.data[end] <= 'F')))
                ++end;
        } else if (scanner->input.data[start] == '0' && end + 1 < scanner->input.size &&
                   (scanner->input.data[end + 1] == 'x' || scanner->input.data[end + 1] == 'X') &&
                   scanner->scanHexadecimal) {
            numberBase = 16;
            end += 2;
            while (end < scanner->input.size && ((scanner->input.data[end] >= '0' && scanner->input.data[end] <= '9') ||
                                                 (scanner->input.data[end] >= 'a' && scanner->input.data[end] <= 'f') ||
                                                 (scanner->input.data[end] >= 'A' && scanner->input.data[end] <= 'F')))
                ++end;
        } else if (scanner->input.data[start] == '0' && end + 1 < scanner->input.size &&
                   (scanner->input.data[end + 1] == 'b' || scanner->input.data[end + 1] == 'B') &&
                   scanner->scanBinary) {
            numberBase = 2;
            numberParseStart = start + 2;
            end += 2;
            while (end < scanner->input.size && (scanner->input.data[end] == '0' || scanner->input.data[end] == '1'))
                ++end;
        } else if (scanner->input.data[start] == '0' && end + 1 < scanner->input.size &&
                   (scanner->input.data[end + 1] == 'o' || scanner->input.data[end + 1] == 'O') && scanner->scanOctal) {
            numberBase = 8;
            numberParseStart = start + 2;
            end += 2;
            while (end < scanner->input.size && scanner->input.data[end] >= '0' && scanner->input.data[end] <= '7')
                ++end;
        } else {
            while (end < scanner->input.size && scanner->input.data[end] >= '0' && scanner->input.data[end] <= '9')
                ++end;
        }
        if (scanner->scanFloat && numberBase == 10 && end < scanner->input.size && scanner->input.data[end] == '.') {
            isFloat = true;
            ++end;
            while (end < scanner->input.size && scanner->input.data[end] >= '0' && scanner->input.data[end] <= '9') {
                ++end;
            }
        }
        if (scanner->scanFloat && numberBase == 10 && end < scanner->input.size &&
            (scanner->input.data[end] == 'e' || scanner->input.data[end] == 'E')) {
            isFloat = true;
            ++end;
            if (end < scanner->input.size && (scanner->input.data[end] == '+' || scanner->input.data[end] == '-')) {
                ++end;
            }
            while (end < scanner->input.size && scanner->input.data[end] >= '0' && scanner->input.data[end] <= '9') {
                ++end;
            }
        }
        if (c_ascii_to_int64 ((CStringView){scanner->input.data + numberParseStart, end - numberParseStart}, numberBase,
                              &integerValue, &consumed) == 0 &&
            consumed == end - numberParseStart && !isFloat) {
            c_scanner_advance (scanner, end);
            if (scanner->integerAsFloat) {
                token->type = C_SCANNER_TOKEN_FLOAT;
                token->floatValue = (double)integerValue;
            } else {
                token->type = C_SCANNER_TOKEN_INTEGER;
                token->integerValue = integerValue;
            }
        } else if (isFloat &&
                   c_ascii_to_double ((CStringView){scanner->input.data + start, end - start}, &floatValue,
                                      &consumed) == 0 &&
                   consumed == end - start) {
            c_scanner_advance (scanner, end);
            token->type = C_SCANNER_TOKEN_FLOAT;
            token->floatValue = floatValue;
        } else {
            if (errno == EOVERFLOW || errno == ERANGE) {
                return c_scanner_set_error (scanner, token, start, C_SCANNER_ERROR_NUMBER_OVERFLOW);
            }
            return c_scanner_set_error (scanner, token, start, C_SCANNER_ERROR_INVALID_NUMBER);
        }
        token->text = (CStringView){scanner->input.data + start, end - start};
        token->startOffset = start;
        token->endOffset = end;
        return 0;
    }
    if ((scanner->input.data[start] == '\'' && scanner->scanStringSingle) ||
        (scanner->input.data[start] == '"' && scanner->scanStringDouble)) {
        char   quote = scanner->input.data[start];
        size_t contentStart = start + 1;
        size_t contentEnd;
        c_scanner_advance (scanner, start + 1);
        while (scanner->offset < scanner->input.size && scanner->input.data[scanner->offset] != quote) {
            if (scanner->input.data[scanner->offset] == '\\') {
                c_scanner_advance (scanner, scanner->offset + 1);
                if (scanner->offset == scanner->input.size) {
                    return c_scanner_set_error (scanner, token, start, C_SCANNER_ERROR_UNEXPECTED_EOF);
                }
                if (!c_scanner_escape ((unsigned char)scanner->input.data[scanner->offset])) {
                    return c_scanner_set_error (scanner, token, scanner->offset, C_SCANNER_ERROR_INVALID_ESCAPE);
                }
            }
            if (c_utf8_next (scanner->input, scanner->offset, &end, &codePoint) != 0) {
                return c_scanner_set_error (scanner, token, scanner->offset, C_SCANNER_ERROR_INVALID_UTF8);
            }
            c_scanner_advance (scanner, end);
        }
        if (scanner->offset == scanner->input.size) {
            return c_scanner_set_error (scanner, token, start, C_SCANNER_ERROR_UNEXPECTED_EOF);
        }
        contentEnd = scanner->offset;
        c_scanner_advance (scanner, scanner->offset + 1);
        token->type = C_SCANNER_TOKEN_STRING;
        token->text = (CStringView){scanner->input.data + contentStart, contentEnd - contentStart};
        token->startOffset = start;
        token->endOffset = scanner->offset;
        return 0;
    }
    if (scanner->input.data[start] == '\\' && scanner->scanCharacter) {
        c_scanner_advance (scanner, start + 1);
        if (scanner->offset == scanner->input.size ||
            c_utf8_next (scanner->input, scanner->offset, &end, &escaped) != 0) {
            return c_scanner_set_error (scanner, token, start, C_SCANNER_ERROR_INVALID_ESCAPE);
        }
        c_scanner_advance (scanner, end);
        token->type = C_SCANNER_TOKEN_CHARACTER;
        token->characterValue = escaped;
        token->text = (CStringView){scanner->input.data + start, scanner->offset - start};
        token->startOffset = start;
        token->endOffset = scanner->offset;
        return 0;
    }
    c_scanner_advance (scanner, end);
    token->type = C_SCANNER_TOKEN_SYMBOL;
    token->text = (CStringView){scanner->input.data + start, end - start};
    token->startOffset = start;
    token->endOffset = end;
    return 0;
}
