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

int main (void)
{
    test_valid ();
    test_invalid ();
    test_encode_and_count ();
    test_grapheme_next ();
    test_word_next ();
    test_sentence_next ();
    assert (c_utf8_validate (c_string_view_from_data (NULL, 0)));
    return 0;
}
