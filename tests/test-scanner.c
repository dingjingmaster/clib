#include <assert.h>
#include <errno.h>

#include <clib/scanner.h>

static void test_scanner_tokens (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("foo 42 1.5 'x' # comment\n/* ok */ +"));
    CScannerToken token;
    size_t        offset = 99;
    size_t        line = 99;
    size_t        column = 99;

    assert (scanner != NULL);
    assert (c_scanner_get_position (scanner, &offset, &line, &column) == 0 && offset == 0 && line == 1 && column == 1);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    assert (c_string_view_equal (token.text, c_string_view_from_cstr ("foo")) && token.line == 1 && token.column == 1);
    assert (c_scanner_get_position (scanner, &offset, &line, &column) == 0 && offset == 3 && line == 1 && column == 4);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER && token.integerValue == 42);
    assert (c_scanner_get_position (scanner, &offset, NULL, NULL) == 0 && offset == 6);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_FLOAT && token.floatValue == 1.5);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_STRING);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.data[0] == '+');
    assert (c_scanner_get_position (scanner, &offset, &line, &column) == 0 && offset == 35 && line == 2 &&
            column == 11);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_EOF);
    assert (c_scanner_get_position (scanner, NULL, NULL, NULL) == 0);
    c_scanner_free (scanner);
    scanner = c_scanner_new (c_string_view_from_cstr ("1.5"));
    assert (scanner != NULL);
    assert (c_scanner_set_scan_float (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER && token.integerValue == 1);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.data[0] == '.');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER && token.integerValue == 5);
    c_scanner_free (scanner);
    scanner = c_scanner_new (c_string_view_from_cstr (" a"));
    assert (scanner != NULL);
    assert (c_scanner_set_skip_whitespace (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.data[0] == ' ');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER &&
            c_string_view_equal (token.text, c_string_view_from_cstr ("a")));
    c_scanner_free (scanner);
    scanner = c_scanner_new (c_string_view_from_cstr ("IF if"));
    assert (scanner != NULL);
    assert (c_scanner_add_symbol (scanner, c_string_view_from_cstr ("if"), 11) == 0);
    assert (c_scanner_set_case_sensitive_symbols (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 11);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 11);
    c_scanner_free (scanner);
    scanner = c_scanner_new (c_string_view_from_cstr ("foo-bar"));
    assert (scanner != NULL);
    assert (c_scanner_set_identifier_dash (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER &&
            c_string_view_equal (token.text, c_string_view_from_cstr ("foo")));
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.data[0] == '-');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER &&
            c_string_view_equal (token.text, c_string_view_from_cstr ("bar")));
    c_scanner_free (scanner);

    errno = 0;
    assert (c_scanner_get_position (NULL, &offset, &line, &column) == -1 && errno == EINVAL);
}

static void test_scanner_symbols (void)
{
    CScanner*     scanner;
    CScannerToken token;
    uint32_t      previousScope = 99;

    scanner = c_scanner_new (c_string_view_from_cstr ("if other if"));
    assert (scanner != NULL);
    assert (c_scanner_add_symbol (scanner, c_string_view_from_cstr ("if"), 7) == 0);
    assert (c_scanner_lookup_symbol (scanner, c_string_view_from_cstr ("if"), &token.symbolValue) == 0 &&
            token.symbolValue == 7);
    assert (c_scanner_set_case_sensitive_symbols (scanner, false) == 0);
    assert (c_scanner_lookup_symbol (scanner, c_string_view_from_cstr ("IF"), &token.symbolValue) == 0 &&
            token.symbolValue == 7);
    assert (c_scanner_set_case_sensitive_symbols (scanner, true) == 0);
    errno = 0;
    assert (c_scanner_lookup_symbol (scanner, c_string_view_from_cstr ("IF"), &token.symbolValue) == -1 &&
            errno == ENOENT && token.symbolValue == 7);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 7);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    assert (c_scanner_add_symbol (scanner, c_string_view_from_cstr ("if"), 9) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 9);
    assert (c_scanner_remove_symbol (scanner, c_string_view_from_cstr ("if")) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_EOF);
    errno = 0;
    assert (c_scanner_remove_symbol (scanner, c_string_view_from_cstr ("if")) == -1 && errno == ENOENT);
    c_scanner_free (scanner);

    scanner = c_scanner_new (c_string_view_from_cstr ("if if"));
    assert (scanner != NULL);
    assert (c_scanner_get_scope (scanner) == 0);
    assert (c_scanner_add_symbol (scanner, c_string_view_from_cstr ("if"), 7) == 0);
    assert (c_scanner_set_scope (scanner, 1, &previousScope) == 0 && previousScope == 0);
    assert (c_scanner_get_scope (scanner) == 1);
    token.symbolValue = 77;
    errno = 0;
    assert (c_scanner_lookup_symbol (scanner, c_string_view_from_cstr ("if"), &token.symbolValue) == -1 &&
            errno == ENOENT && token.symbolValue == 77);
    assert (c_scanner_add_symbol (scanner, c_string_view_from_cstr ("if"), 9) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 9);
    assert (c_scanner_set_scope (scanner, 0, NULL) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 7);
    c_scanner_free (scanner);

    assert (c_scanner_get_scope (NULL) == 0);
    errno = 0;
    assert (c_scanner_set_scope (NULL, 1, &previousScope) == -1 && errno == EINVAL && previousScope == 0);
}

static void test_scanner_scope_symbols (void)
{
    CScanner*     scanner;
    CScannerToken token;
    int64_t       value = 77;

    scanner = c_scanner_new (c_string_view_from_cstr ("if if"));
    assert (scanner != NULL);
    assert (c_scanner_get_scope (scanner) == 0);
    assert (c_scanner_scope_add_symbol (scanner, 2, c_string_view_from_cstr ("if"), 22) == 0);
    assert (c_scanner_get_scope (scanner) == 0);
    errno = 0;
    assert (c_scanner_lookup_symbol (scanner, c_string_view_from_cstr ("if"), &value) == -1 && errno == ENOENT &&
            value == 77);
    assert (c_scanner_scope_lookup_symbol (scanner, 2, c_string_view_from_cstr ("if"), &value) == 0 && value == 22);
    assert (c_scanner_set_scope (scanner, 2, NULL) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 22);
    assert (c_scanner_set_scope (scanner, 0, NULL) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    assert (c_scanner_scope_remove_symbol (scanner, 2, c_string_view_from_cstr ("if")) == 0);
    errno = 0;
    assert (c_scanner_scope_lookup_symbol (scanner, 2, c_string_view_from_cstr ("if"), &value) == -1 &&
            errno == ENOENT && value == 22);
    assert (c_scanner_get_scope (scanner) == 0);
    c_scanner_free (scanner);

    errno = 0;
    assert (c_scanner_scope_add_symbol (NULL, 1, c_string_view_from_cstr ("if"), 1) == -1 && errno == EINVAL);
    assert (c_scanner_scope_remove_symbol (NULL, 1, c_string_view_from_cstr ("if")) == -1 && errno == EINVAL);
    assert (c_scanner_scope_lookup_symbol (NULL, 1, c_string_view_from_cstr ("if"), &value) == -1 && errno == EINVAL);
}

static void test_scanner_scope_0_fallback (void)
{
    CScanner*     scanner;
    CScannerToken token;
    int64_t       value = 77;

    scanner = c_scanner_new (c_string_view_from_cstr ("if local"));
    assert (scanner != NULL);
    assert (c_scanner_scope_add_symbol (scanner, 0, c_string_view_from_cstr ("if"), 7) == 0);
    assert (c_scanner_scope_add_symbol (scanner, 2, c_string_view_from_cstr ("local"), 22) == 0);
    assert (c_scanner_set_scope (scanner, 2, NULL) == 0);

    errno = 0;
    assert (c_scanner_lookup_symbol (scanner, c_string_view_from_cstr ("if"), &value) == -1 && errno == ENOENT &&
            value == 77);
    assert (c_scanner_set_scope_0_fallback (scanner, true) == 0);
    assert (c_scanner_lookup_symbol (scanner, c_string_view_from_cstr ("if"), &value) == 0 && value == 7);
    errno = 0;
    value = 77;
    assert (c_scanner_scope_lookup_symbol (scanner, 2, c_string_view_from_cstr ("if"), &value) == -1 &&
            errno == ENOENT && value == 77);

    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 7);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.symbolValue == 22);
    c_scanner_free (scanner);

    errno = 0;
    assert (c_scanner_set_scope_0_fallback (NULL, true) == -1 && errno == EINVAL);
}

struct ScannerSymbolVisitData
{
    size_t  count;
    int64_t sum;
    bool    sawIf;
    bool    sawElse;
};

static void visit_scanner_symbol (CStringView name, int64_t value, void* userData)
{
    struct ScannerSymbolVisitData* data = userData;

    ++data->count;
    data->sum += value;
    if (c_string_view_equal (name, c_string_view_from_cstr ("if")))
        data->sawIf = true;
    if (c_string_view_equal (name, c_string_view_from_cstr ("else")))
        data->sawElse = true;
}

static void test_scanner_scope_foreach_symbol (void)
{
    CScanner*                     scanner;
    struct ScannerSymbolVisitData data = {0, 0, false, false};

    scanner = c_scanner_new (c_string_view_from_cstr ("if"));
    assert (scanner != NULL);
    assert (c_scanner_scope_add_symbol (scanner, 0, c_string_view_from_cstr ("if"), 7) == 0);
    assert (c_scanner_scope_add_symbol (scanner, 2, c_string_view_from_cstr ("if"), 22) == 0);
    assert (c_scanner_scope_add_symbol (scanner, 2, c_string_view_from_cstr ("else"), 33) == 0);
    assert (c_scanner_get_scope (scanner) == 0);
    assert (c_scanner_scope_foreach_symbol (scanner, 2, visit_scanner_symbol, &data) == 0);
    assert (data.count == 2 && data.sum == 55 && data.sawIf && data.sawElse);
    assert (c_scanner_get_scope (scanner) == 0);
    data.count = 0;
    data.sum = 0;
    data.sawIf = false;
    data.sawElse = false;
    assert (c_scanner_scope_foreach_symbol (scanner, 9, visit_scanner_symbol, &data) == 0);
    assert (data.count == 0 && data.sum == 0 && !data.sawIf && !data.sawElse);
    c_scanner_free (scanner);

    errno = 0;
    assert (c_scanner_scope_foreach_symbol (NULL, 2, visit_scanner_symbol, &data) == -1 && errno == EINVAL);
    scanner = c_scanner_new (c_string_view_from_cstr ("if"));
    assert (scanner != NULL);
    assert (c_scanner_scope_foreach_symbol (scanner, 2, NULL, &data) == -1 && errno == EINVAL);
    c_scanner_free (scanner);
}

static void test_scanner_errors (void)
{
    CScanner*     scanner;
    CScannerToken token;

    scanner = c_scanner_new (c_string_view_from_cstr ("/*"));
    assert (scanner != NULL);
    errno = 0;
    assert (c_scanner_next (scanner, &token) == -1 && errno == EINVAL && token.type == C_SCANNER_TOKEN_ERROR);
    c_scanner_free (scanner);
    scanner = c_scanner_new (c_string_view_from_data ("\xFF", 1));
    assert (scanner != NULL);
    errno = 0;
    assert (c_scanner_next (scanner, &token) == -1 && errno == EILSEQ && token.error == C_SCANNER_ERROR_INVALID_UTF8);
    c_scanner_free (scanner);
    scanner = c_scanner_new (c_string_view_from_cstr ("'\\q'"));
    assert (scanner != NULL);
    errno = 0;
    assert (c_scanner_next (scanner, &token) == -1 && errno == EINVAL && token.error == C_SCANNER_ERROR_INVALID_ESCAPE);
    c_scanner_free (scanner);
}

static void test_scanner_peek (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("foo 42"));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_peek (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    assert (c_string_view_equal (token.text, c_string_view_from_cstr ("foo")) && token.startOffset == 0 &&
            token.endOffset == 3 && token.line == 1 && token.column == 1);
    assert (!c_scanner_is_finished (scanner));
    assert (c_scanner_peek (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    assert (c_string_view_equal (token.text, c_string_view_from_cstr ("foo")));
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    assert (c_string_view_equal (token.text, c_string_view_from_cstr ("foo")));
    assert (c_scanner_peek (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER);
    assert (token.integerValue == 42 && token.startOffset == 4 && token.endOffset == 6);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER);
    assert (token.integerValue == 42);
    assert (c_scanner_peek (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_EOF);
    assert (!c_scanner_is_finished (scanner));
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_EOF);
    assert (c_scanner_is_finished (scanner));
    assert (c_scanner_peek (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_EOF);
    c_scanner_free (scanner);

    scanner = c_scanner_new (c_string_view_from_cstr ("/*"));
    assert (scanner != NULL);
    errno = 0;
    assert (c_scanner_peek (scanner, &token) == -1 && errno == EINVAL && token.type == C_SCANNER_TOKEN_ERROR &&
            token.error == C_SCANNER_ERROR_UNEXPECTED_EOF);
    assert (!c_scanner_is_finished (scanner));
    errno = 0;
    assert (c_scanner_next (scanner, &token) == -1 && errno == EINVAL && token.type == C_SCANNER_TOKEN_ERROR &&
            token.error == C_SCANNER_ERROR_UNEXPECTED_EOF);
    assert (c_scanner_is_finished (scanner));
    c_scanner_free (scanner);

    errno = 0;
    assert (c_scanner_peek (NULL, &token) == -1 && errno == EINVAL);
    scanner = c_scanner_new (c_string_view_from_cstr ("x"));
    assert (scanner != NULL);
    errno = 0;
    assert (c_scanner_peek (scanner, NULL) == -1 && errno == EINVAL);
    c_scanner_free (scanner);
}

static void test_scanner_configuration (void)
{
    CScanner*     scanner;
    CScannerToken token;

    scanner = c_scanner_new (c_string_view_from_cstr ("# comment"));
    assert (scanner != NULL);
    assert (c_scanner_set_skip_comments (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.data[0] == '#');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    c_scanner_free (scanner);

    scanner = c_scanner_new (c_string_view_from_cstr ("# line\n/* block */ value"));
    assert (scanner != NULL);
    assert (c_scanner_set_skip_single_comments (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.data[0] == '#');
    c_scanner_free (scanner);

    scanner = c_scanner_new (c_string_view_from_cstr ("// ignored\nvalue"));
    assert (scanner != NULL);
    assert (c_scanner_set_skip_cpp_comments (scanner, true) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER && token.text.size == 5 &&
            token.line == 2 && token.column == 1);
    c_scanner_free (scanner);

    scanner = c_scanner_new (c_string_view_from_cstr ("// text\nvalue"));
    assert (scanner != NULL);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.size == 1 &&
            token.text.data[0] == '/');
    assert (c_scanner_set_skip_cpp_comments (scanner, true) == 0);
    c_scanner_free (scanner);
    scanner = c_scanner_new (c_string_view_from_cstr ("/* block */ value"));
    assert (scanner != NULL);
    assert (c_scanner_set_skip_multi_comments (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.data[0] == '/');
    c_scanner_free (scanner);
    errno = 0;
    assert (c_scanner_set_skip_comments (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_skip_single_comments (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_skip_cpp_comments (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_skip_multi_comments (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_identifier_dash (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_case_sensitive_symbols (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_skip_whitespace (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_skip_characters (NULL, c_string_view_from_cstr (" ")) == -1 && errno == EINVAL);
    assert (c_scanner_set_scan_float (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_integer_as_float (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_scan_strings (NULL, true, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_scan_identifier (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_identifier_as_string (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_scan_symbols (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_scan_character (NULL, true) == -1 && errno == EINVAL);
    assert (c_scanner_remove_symbol (NULL, c_string_view_from_cstr ("x")) == -1 && errno == EINVAL);
}

static void test_scanner_number_bases (void)
{
    CScanner*     scanner;
    CScannerToken token;

    scanner = c_scanner_new (c_string_view_from_cstr ("0b101 0o17 0x2a"));
    assert (scanner != NULL);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER && token.integerValue == 5);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER && token.integerValue == 15);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER && token.integerValue == 42);
    c_scanner_free (scanner);

    scanner = c_scanner_new (c_string_view_from_cstr ("0x10"));
    assert (scanner != NULL);
    assert (c_scanner_set_number_bases (scanner, true, true, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER && token.integerValue == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER &&
            c_string_view_equal (token.text, c_string_view_from_cstr ("x10")));
    c_scanner_free (scanner);
    errno = 0;
    assert (c_scanner_set_number_bases (NULL, true, true, true) == -1 && errno == EINVAL);
    assert (c_scanner_set_scan_hex_dollar (NULL, true) == -1 && errno == EINVAL);
}

static void test_scanner_hex_dollar (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("$FF"));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_set_scan_hex_dollar (scanner, true) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_INTEGER &&
            token.integerValue == 255);
    c_scanner_free (scanner);
}

static void test_scanner_integer_as_float (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("42"));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_set_integer_as_float (scanner, true) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_FLOAT && token.floatValue == 42.0);
    c_scanner_free (scanner);
}

static void test_scanner_strings (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("'single' \"double\""));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_set_scan_strings (scanner, false, true) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.size == 1 &&
            token.text.data[0] == '\'');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.size == 1 &&
            token.text.data[0] == '\'');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_STRING);
    c_scanner_free (scanner);
}

static void test_scanner_identifier_configuration (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("foo 世界"));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_set_scan_identifier (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.size == 1 &&
            token.text.data[0] == 'f');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.size == 1 &&
            token.text.data[0] == 'o');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.size == 1 &&
            token.text.data[0] == 'o');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.size == 3);
    c_scanner_free (scanner);
}

static void test_scanner_identifier_as_string (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("name"));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_set_identifier_as_string (scanner, true) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_STRING &&
            c_string_view_equal (token.text, c_string_view_from_cstr ("name")));
    c_scanner_free (scanner);
}

static void test_scanner_symbol_configuration (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("if"));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_add_symbol (scanner, c_string_view_from_cstr ("if"), 7) == 0);
    assert (c_scanner_set_scan_symbols (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER &&
            c_string_view_equal (token.text, c_string_view_from_cstr ("if")));
    c_scanner_free (scanner);
}

static void test_scanner_character_configuration (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("\\n"));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_set_scan_character (scanner, false) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_SYMBOL && token.text.size == 1 &&
            token.text.data[0] == '\\');
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER && token.text.size == 1 &&
            token.text.data[0] == 'n');
    c_scanner_free (scanner);
}

static void test_scanner_skip_characters (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("\fvalue"));
    CScannerToken token;

    assert (scanner != NULL);
    assert (c_scanner_set_skip_characters (scanner, c_string_view_from_cstr ("\f")) == 0);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER &&
            c_string_view_equal (token.text, c_string_view_from_cstr ("value")));
    c_scanner_free (scanner);
}

static void test_scanner_finished (void)
{
    CScanner*     scanner = c_scanner_new (c_string_view_from_cstr ("x"));
    CScannerToken token;

    assert (scanner != NULL && !c_scanner_is_finished (scanner));
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_IDENTIFIER);
    assert (c_scanner_next (scanner, &token) == 0 && token.type == C_SCANNER_TOKEN_EOF);
    assert (c_scanner_is_finished (scanner));
    c_scanner_free (scanner);
}

int main (void)
{
    test_scanner_tokens ();
    test_scanner_symbols ();
    test_scanner_scope_symbols ();
    test_scanner_scope_0_fallback ();
    test_scanner_scope_foreach_symbol ();
    test_scanner_errors ();
    test_scanner_peek ();
    test_scanner_configuration ();
    test_scanner_number_bases ();
    test_scanner_strings ();
    test_scanner_identifier_configuration ();
    test_scanner_identifier_as_string ();
    test_scanner_symbol_configuration ();
    test_scanner_character_configuration ();
    test_scanner_skip_characters ();
    test_scanner_finished ();
    test_scanner_hex_dollar ();
    test_scanner_integer_as_float ();
    return 0;
}
