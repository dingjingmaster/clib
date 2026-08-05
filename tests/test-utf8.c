#include <clib/charset.h>
#include <clib/memory.h>
#include <clib/utf8.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

static void test_valid (void)
{
    static const char text[] = "A\xE2\x82\xAC\xF0\x9F\x98\x80";
    CStringView       view = c_string_view_from_data (text, sizeof (text) - 1);
    CStringView       euroView;
    uint32_t          codePoint = 0;
    size_t            errorOffset = 0;
    size_t            width = 0;

    assert (c_utf8_validate (view));
    assert (c_utf8_validate_with_error (view, &errorOffset) == 0 && errorOffset == view.size);
    assert (c_utf8_decode (view, &codePoint, &width) == 0 && codePoint == 'A' && width == 1);
    assert (c_string_view_subview (view, 1, view.size - 1, &euroView) == 0);
    assert (c_utf8_decode (euroView, &codePoint, &width) == 0 && codePoint == 0x20ac && width == 3);
}

static void test_invalid (void)
{
    static const unsigned char overlong[] = {0xc0, 0x80};
    static const unsigned char surrogate[] = {0xed, 0xa0, 0x80};
    static const unsigned char tooLarge[] = {0xf4, 0x90, 0x80, 0x80};
    static const unsigned char truncated[] = {0xe2, 0x82};
    CStringView                view;
    uint32_t                   codePoint = 0;
    size_t                     errorOffset = 0;
    size_t                     width = 0;

    view = c_string_view_from_data ((const char*)overlong, sizeof (overlong));
    assert (!c_utf8_validate (view));
    view = c_string_view_from_data ((const char*)surrogate, sizeof (surrogate));
    assert (!c_utf8_validate (view));
    view = c_string_view_from_data ((const char*)tooLarge, sizeof (tooLarge));
    assert (!c_utf8_validate (view));
    view = c_string_view_from_data ((const char*)truncated, sizeof (truncated));
    errno = 0;
    assert (c_utf8_decode (view, &codePoint, &width) == -1 && errno == EILSEQ);
    errno = 0;
    assert (c_utf8_validate_with_error (view, &errorOffset) == -1 && errorOffset == 0 && errno == EILSEQ);
    errno = 0;
    assert (c_utf8_decode (c_string_view_from_data (NULL, 0), &codePoint, &width) == -1 && errno == EINVAL);
}

static void test_encode_and_count (void)
{
    static const unsigned char expected[] = {0xf0, 0x9f, 0x98, 0x80};
    static const char          text[] = "A\xE2\x82\xAC\xF0\x9F\x98\x80";
    char                       buffer[4] = {0};
    size_t                     count = 0;
    size_t                     nextOffset = 0;
    size_t                     previousOffset = 0;
    size_t                     width = 0;
    uint32_t                   codePoint = 0;

    assert (c_utf8_encode (0x1f600, buffer, sizeof (buffer), &width) == 0 && width == 4);
    assert (memcmp (buffer, expected, sizeof (expected)) == 0);
    assert (c_utf8_encode ('A', buffer, sizeof (buffer), &width) == 0 && width == 1 && buffer[0] == 'A');
    assert (c_utf8_count (c_string_view_from_data (text, sizeof (text) - 1), &count) == 0 && count == 3);
    assert (c_utf8_count (c_string_view_from_data (NULL, 0), &count) == 0 && count == 0);
    assert (c_utf8_next (c_string_view_from_data (text, sizeof (text) - 1), 1, &nextOffset, &codePoint) == 0 &&
            nextOffset == 4 && codePoint == 0x20ac);
    assert (c_utf8_next (c_string_view_from_data (text, sizeof (text) - 1), 4, &nextOffset, &codePoint) == 0 &&
            nextOffset == sizeof (text) - 1 && codePoint == 0x1f600);
    assert (c_utf8_previous (c_string_view_from_data (text, sizeof (text) - 1), sizeof (text) - 1, &previousOffset,
                             &codePoint) == 0 &&
            previousOffset == 4 && codePoint == 0x1f600);
    assert (c_utf8_previous (c_string_view_from_data (text, sizeof (text) - 1), 4, &previousOffset, &codePoint) == 0 &&
            previousOffset == 1 && codePoint == 0x20ac);
    assert (c_utf8_previous (c_string_view_from_data (text, sizeof (text) - 1), 1, &previousOffset, &codePoint) == 0 &&
            previousOffset == 0 && codePoint == 'A');
    errno = 0;
    assert (c_utf8_encode (0xd800, buffer, sizeof (buffer), &width) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_utf8_encode (0x20ac, buffer, 2, &width) == -1 && errno == ERANGE);
    errno = 0;
    assert (c_utf8_next (c_string_view_from_data (text, sizeof (text) - 1), sizeof (text) - 1, &nextOffset,
                         &codePoint) == -1 &&
            errno == ERANGE);
    errno = 0;
    assert (c_utf8_previous (c_string_view_from_data (text, sizeof (text) - 1), 0, &previousOffset, &codePoint) == -1 &&
            errno == ERANGE);
}

static void test_grapheme_next (void)
{
    static const unsigned char text[] = {'a',  0xcc, 0x81, '\r', '\n', 0xf0, 0x9f, 0x91, 0xa9, 0xe2, 0x80, 0x8d,
                                         0xf0, 0x9f, 0x92, 0xbb, 0xf0, 0x9f, 0x87, 0xba, 0xf0, 0x9f, 0x87, 0xb3};
    static const unsigned char indic[] = {0xe0, 0xa4, 0x95, 0xe0, 0xa5, 0x8d, 0xe0, 0xa4, 0xbc, 0xe0, 0xa4, 0x95, 'x'};
    static const unsigned char doubleLinker[] = {0xe0, 0xa4, 0x95, 0xe0, 0xa5, 0x8d, 0xe0,
                                                 0xa5, 0x8d, 0xe0, 0xa4, 0xa4, 'x'};
    CStringView                textView = c_string_view_from_data ((const char*)text, sizeof (text));
    CStringView                indicView = c_string_view_from_data ((const char*)indic, sizeof (indic));
    CStringView doubleLinkerView = c_string_view_from_data ((const char*)doubleLinker, sizeof (doubleLinker));
    size_t      nextOffset;

    assert (c_utf8_grapheme_next (textView, 0, &nextOffset) == 0 && nextOffset == 3);
    assert (c_utf8_grapheme_next (textView, 3, &nextOffset) == 0 && nextOffset == 5);
    assert (c_utf8_grapheme_next (textView, 5, &nextOffset) == 0 && nextOffset == 16);
    assert (c_utf8_grapheme_next (textView, 16, &nextOffset) == 0 && nextOffset == sizeof (text));
    assert (c_utf8_grapheme_next (indicView, 0, &nextOffset) == 0 && nextOffset == 12);
    assert (c_utf8_grapheme_next (indicView, 12, &nextOffset) == 0 && nextOffset == sizeof (indic));
    assert (c_utf8_grapheme_next (doubleLinkerView, 0, &nextOffset) == 0 && nextOffset == 12);
    errno = 0;
    assert (c_utf8_grapheme_next (textView, sizeof (text), &nextOffset) == -1 && errno == ERANGE);
}

static void test_word_next (void)
{
    static const char text[] = "can't 1,2";
    CStringView       view = c_string_view_from_data (text, sizeof (text) - 1);
    size_t            nextOffset;

    assert (c_utf8_word_next (view, 0, &nextOffset) == 0 && nextOffset == 5);
    assert (c_utf8_word_next (view, 5, &nextOffset) == 0 && nextOffset == 6);
    assert (c_utf8_word_next (view, 6, &nextOffset) == 0 && nextOffset == sizeof (text) - 1);
    errno = 0;
    assert (c_utf8_word_next (view, view.size, &nextOffset) == -1 && errno == ERANGE);
}

static void test_sentence_next (void)
{
    static const char text[] = "He said. Next";
    CStringView       view = c_string_view_from_data (text, sizeof (text) - 1);
    size_t            nextOffset;

    assert (c_utf8_sentence_next (view, 0, &nextOffset) == 0 && nextOffset == 9);
    assert (c_utf8_sentence_next (view, 9, &nextOffset) == 0 && nextOffset == sizeof (text) - 1);
    errno = 0;
    assert (c_utf8_sentence_next (view, view.size, &nextOffset) == -1 && errno == ERANGE);
}

static void test_charset_convert (void)
{
    static const char latin[] = {'A', (char)0xe9};
    static const char utf8[] = "A\xc3\xa9";
    static const char euro[] = "\xe2\x82\xac";
    static const char utf16[] = {'A', 0, (char)0x3d, (char)0xd8, 0, (char)0xde};
    static const char utf32[] = {0, 0, 0, 'A', 0, 0, 0, (char)0xe9};
    static const char windows1252[] = {(char)0x80, (char)0x82};
    static const char windows1251[] = {(char)0xcf, (char)0xf0, (char)0xe8, (char)0xe2, (char)0xe5, (char)0xf2};
    static const char iso885915[] = {(char)0xa4, (char)0xbc};
    static const char iso88592[] = {(char)0xa1, (char)0xb9};
    static const char iso88595[] = {(char)0xa1, (char)0xb0};
    static const char iso88597[] = {(char)0xb6, (char)0xc1};
    static const char iso88599[] = {(char)0xd0, (char)0xdd, (char)0xde, (char)0xf0, (char)0xfd, (char)0xfe};
    static const char iso88599_utf8[] = "\xc4\x9e\xc4\xb0\xc5\x9e\xc4\x9f\xc4\xb1\xc5\x9f";
    char              buffer[16];
    size_t            required;
    size_t            errorOffset;
    CStringView       invalidView = {NULL, 1};

    assert (c_charset_convert (c_string_view_from_data (latin, sizeof (latin)), C_CHARSET_ISO_8859_1, C_CHARSET_UTF8,
                               buffer, sizeof (buffer), &required) == 0 &&
            required == 3 && memcmp (buffer, utf8, required) == 0);
    assert (c_charset_convert (c_string_view_from_data (utf8, sizeof (utf8) - 1), C_CHARSET_UTF8, C_CHARSET_ISO_8859_1,
                               buffer, sizeof (buffer), &required) == 0 &&
            required == 2 && memcmp (buffer, latin, required) == 0);
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data (euro, sizeof (euro) - 1), C_CHARSET_UTF8, C_CHARSET_ISO_8859_1,
                               buffer, sizeof (buffer), &required) == -1 &&
            errno == EILSEQ);
    errorOffset = 17;
    errno = 0;
    assert (c_charset_convert_with_error (c_string_view_from_data ("A\xe2\x82\xac", 4), C_CHARSET_UTF8,
                                          C_CHARSET_ISO_8859_1, buffer, sizeof (buffer), &required,
                                          &errorOffset) == -1 &&
            errno == EILSEQ && errorOffset == 1);
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data (utf8, sizeof (utf8) - 1), C_CHARSET_UTF8, C_CHARSET_ISO_8859_1,
                               buffer, 1, &required) == -1 &&
            errno == ERANGE && required == 2);
    memset (buffer, 0xa5, sizeof (buffer));
    required = 23;
    errorOffset = 31;
    errno = 0;
    assert (c_charset_convert_with_error (c_string_view_from_data (utf8, sizeof (utf8) - 1), C_CHARSET_UTF8,
                                          C_CHARSET_ISO_8859_1, buffer, 1, &required, &errorOffset) == -1 &&
            errno == ERANGE && required == 2 && errorOffset == 31 && (unsigned char)buffer[0] == 0xa5);
    required = 23;
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data ("A", 1), (CCharsetEncoding)99, C_CHARSET_UTF8, buffer,
                               sizeof (buffer), &required) == -1 &&
            errno == EINVAL && required == 23);
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data ("\x80", 1), C_CHARSET_ASCII, C_CHARSET_UTF8, buffer,
                               sizeof (buffer), &required) == -1 &&
            errno == EILSEQ);
    errorOffset = 17;
    errno = 0;
    assert (c_charset_convert_with_error (c_string_view_from_data ("A\x80", 2), C_CHARSET_ASCII, C_CHARSET_UTF8, buffer,
                                          sizeof (buffer), &required, &errorOffset) == -1 &&
            errno == EILSEQ && errorOffset == 1);
    assert (c_charset_convert (c_string_view_from_data (NULL, 0), C_CHARSET_ASCII, C_CHARSET_UTF8, NULL, 0,
                               &required) == 0 &&
            required == 0);
    assert (c_charset_convert (c_string_view_from_data (utf16, sizeof (utf16)), C_CHARSET_UTF16LE, C_CHARSET_UTF8,
                               buffer, sizeof (buffer), &required) == 0 &&
            required == 5 && memcmp (buffer, "A\xf0\x9f\x98\x80", required) == 0);
    assert (c_charset_convert (c_string_view_from_data (utf8, sizeof (utf8) - 1), C_CHARSET_UTF8, C_CHARSET_UTF32BE,
                               buffer, sizeof (buffer), &required) == 0 &&
            required == 8 && memcmp (buffer, utf32, required) == 0);
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data ("\x00\xd8", 2), C_CHARSET_UTF16LE, C_CHARSET_UTF8, buffer,
                               sizeof (buffer), &required) == -1 &&
            errno == EILSEQ);
    assert (c_charset_convert (c_string_view_from_data (windows1252, sizeof (windows1252)), C_CHARSET_WINDOWS_1252,
                               C_CHARSET_UTF8, buffer, sizeof (buffer), &required) == 0 &&
            required == 6 && memcmp (buffer, "\xe2\x82\xac\xe2\x80\x9a", required) == 0);
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data ("\x81", 1), C_CHARSET_WINDOWS_1252, C_CHARSET_UTF8, buffer,
                               sizeof (buffer), &required) == -1 &&
            errno == EILSEQ);
    assert (c_charset_convert (c_string_view_from_data (windows1251, sizeof (windows1251)), C_CHARSET_WINDOWS_1251,
                               C_CHARSET_UTF8, buffer, sizeof (buffer), &required) == 0 &&
            required == 12 && memcmp (buffer, "\xd0\x9f\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82", required) == 0);
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data ("\x98", 1), C_CHARSET_WINDOWS_1251, C_CHARSET_UTF8, buffer,
                               sizeof (buffer), &required) == -1 &&
            errno == EILSEQ);
    assert (c_charset_convert (c_string_view_from_data (iso885915, sizeof (iso885915)), C_CHARSET_ISO_8859_15,
                               C_CHARSET_UTF8, buffer, sizeof (buffer), &required) == 0 &&
            required == 5 && memcmp (buffer, "\xe2\x82\xac\xc5\x92", required) == 0);
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data ("\xa4", 1), C_CHARSET_ISO_8859_1, C_CHARSET_ISO_8859_15, buffer,
                               sizeof (buffer), &required) == -1 &&
            errno == EILSEQ);
    assert (c_charset_convert (c_string_view_from_data (iso88592, sizeof (iso88592)), C_CHARSET_ISO_8859_2,
                               C_CHARSET_UTF8, buffer, sizeof (buffer), &required) == 0 &&
            required == 4 && memcmp (buffer, "\xc4\x84\xc5\xa1", required) == 0);
    assert (c_charset_convert (c_string_view_from_data (iso88595, sizeof (iso88595)), C_CHARSET_ISO_8859_5,
                               C_CHARSET_UTF8, buffer, sizeof (buffer), &required) == 0 &&
            required == 4 && memcmp (buffer, "\xd0\x81\xd0\x90", required) == 0);
    assert (c_charset_convert (c_string_view_from_data (iso88597, sizeof (iso88597)), C_CHARSET_ISO_8859_7,
                               C_CHARSET_UTF8, buffer, sizeof (buffer), &required) == 0 &&
            required == 4 && memcmp (buffer, "\xce\x86\xce\x91", required) == 0);
    assert (c_charset_convert (c_string_view_from_data (iso88599, sizeof (iso88599)), C_CHARSET_ISO_8859_9,
                               C_CHARSET_UTF8, buffer, sizeof (buffer), &required) == 0 &&
            required == sizeof (iso88599_utf8) - 1 && memcmp (buffer, iso88599_utf8, required) == 0);
    assert (c_charset_convert (c_string_view_from_data (iso88599_utf8, sizeof (iso88599_utf8) - 1), C_CHARSET_UTF8,
                               C_CHARSET_ISO_8859_9, buffer, sizeof (buffer), &required) == 0 &&
            required == sizeof (iso88599) && memcmp (buffer, iso88599, required) == 0);
    errno = 0;
    assert (c_charset_convert (c_string_view_from_data ("\xc3\x90", 2), C_CHARSET_UTF8, C_CHARSET_ISO_8859_9, buffer,
                               sizeof (buffer), &required) == -1 &&
            errno == EILSEQ);
    required = 23;
    errno = 0;
    assert (c_charset_convert_with_error (c_string_view_from_data ("A", 1), C_CHARSET_UTF8, C_CHARSET_UTF8, buffer,
                                          sizeof (buffer), &required, NULL) == -1 &&
            errno == EINVAL && required == 23);
    required = 23;
    errorOffset = 17;
    errno = 0;
    assert (c_charset_convert_with_error (invalidView, C_CHARSET_UTF8, C_CHARSET_UTF8, buffer, sizeof (buffer),
                                          &required, &errorOffset) == -1 &&
            errno == EINVAL && required == 23 && errorOffset == 17);
    {
        const char invalidFallback[] = {'A', (char)0xff, 'B'};
        assert (c_charset_convert_with_fallback (c_string_view_from_data (invalidFallback, 3), C_CHARSET_UTF8,
                                                 C_CHARSET_UTF8, buffer, sizeof (buffer), &required, '?') == 0 &&
                required == 3 && memcmp (buffer, "A?B", 3) == 0);
    }
    assert (c_charset_convert_with_fallback (c_string_view_from_cstr ("€"), C_CHARSET_UTF8, C_CHARSET_ISO_8859_1,
                                             buffer, sizeof (buffer), &required, '?') == 0 &&
            required == 1 && buffer[0] == '?');
    assert (c_utf8_casefold (c_string_view_from_cstr ("ABC"), buffer, sizeof (buffer), &required) == 0 &&
            required == 3 && memcmp (buffer, "abc", 3) == 0);
    assert (c_utf8_substring (c_string_view_from_cstr ("hello"), 1, 3, buffer, sizeof (buffer), &required) == 0 &&
            required == 3 && memcmp (buffer, "ell", 3) == 0);
    {
        uint32_t codePoints[4];
        uint16_t codeUnits[4];
        size_t   codePointCount;
        assert (c_utf8_to_ucs4 (c_string_view_from_cstr ("A€"), codePoints, 4, &codePointCount) == 0 &&
                codePointCount == 2 && codePoints[0] == 'A' && codePoints[1] == 0x20ac);
        assert (c_ucs4_to_utf8 (codePoints, codePointCount, buffer, sizeof (buffer), &required) == 0 && required == 4 &&
                memcmp (buffer, "A€", required) == 0);
        assert (c_utf8_to_utf16 (c_string_view_from_cstr ("A😀"), codeUnits, 4, &codePointCount) == 0 &&
                codePointCount == 3 && codeUnits[1] == 0xd83d && codeUnits[2] == 0xde00);
        assert (c_utf16_to_utf8 (codeUnits, codePointCount, buffer, sizeof (buffer), &required) == 0 && required == 5 &&
                memcmp (buffer, "A😀", required) == 0);
    }
}

static void test_named_charset_convert (void)
{
    char*  converted = NULL;
    size_t bytesRead = 0;
    size_t bytesWritten = 0;

    assert (c_charset_convert_named (c_string_view_from_cstr ("caf\303\251"), "UTF-8", "ISO-8859-1", &converted,
                                     &bytesRead, &bytesWritten) == 0);
    assert (bytesRead == 5 && bytesWritten == 4 && memcmp (converted, "caf\351", 4) == 0);
    c_free (converted);
    converted = NULL;
    assert (c_charset_convert_named (c_string_view_from_cstr ("caf\351"), "ISO-8859-1", "UTF-8", &converted, NULL,
                                     NULL) == 0);
    assert (strcmp (converted, "caf\303\251") == 0);
    c_free (converted);
    assert (c_locale_to_utf8 (c_string_view_from_cstr ("plain"), &converted, NULL, NULL) == 0);
    assert (strcmp (converted, "plain") == 0);
    c_free (converted);
}

static void test_charset_converter (void)
{
#if !defined(_WIN32)
    CCharsetConverter* converter;
    const char*        input = "caf\303\251";
    char               output[32];
    const char*        inputCursor = input;
    char*              outputCursor = output;
    size_t             inputBytes = 5;
    size_t             outputBytes = sizeof (output);

    assert (c_convert_error_quark () != C_QUARK_INVALID);
    assert (c_convert_error_from_errno (EILSEQ) == C_CONVERT_ERROR_ILLEGAL_SEQUENCE &&
            c_convert_error_from_errno (EINVAL) == C_CONVERT_ERROR_INCOMPLETE_SEQUENCE &&
            c_convert_error_from_errno (ENOMEM) == C_CONVERT_ERROR_FAILED);
    converter = c_charset_converter_new ("UTF-8", "ISO-8859-1");
    assert (converter != NULL);
    assert (c_charset_converter_convert (converter, &inputCursor, &inputBytes, &outputCursor, &outputBytes) == 0);
    assert (inputBytes == 0 && output[0] == 'c' && output[3] == (char)0xe9);
    assert (c_charset_converter_reset (converter) == 0);
    c_charset_converter_free (converter);
#endif
}

int main (void)
{
    test_valid ();
    test_invalid ();
    test_encode_and_count ();
    test_grapheme_next ();
    test_word_next ();
    test_sentence_next ();
    test_charset_convert ();
    test_named_charset_convert ();
    test_charset_converter ();
    assert (c_utf8_validate (c_string_view_from_data (NULL, 0)));
    return 0;
}
