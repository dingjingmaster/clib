#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <clib/regex.h>

static void test_regex (void)
{
    CRegex*       regex;
    CRegexCapture captures[3];
    bool          matched;
    size_t        count;
    size_t        errorOffset;

    regex = c_regex_new (c_string_view_from_cstr ("^(hello|你好)$"), &errorOffset);
    assert (regex != NULL && errorOffset == strlen ("^(hello|你好)$"));
    assert (c_regex_match (regex, c_string_view_from_cstr ("你好"), &matched) == 0 && matched);
    assert (c_regex_match (regex, c_string_view_from_cstr ("world"), &matched) == 0 && !matched);
    errno = 0;
    assert (c_regex_match_captures (regex, c_string_view_from_cstr ("你好"), NULL, 0, &count) == -1 &&
            errno == ERANGE && count == 2);
    c_regex_free (regex);

    regex = c_regex_new (c_string_view_from_cstr ("^(a)?(b)$"), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_match_captures (regex, c_string_view_from_cstr ("b"), captures, 3, &count) == 0 && count == 3 &&
            captures[0].start == 0 && captures[0].end == 1 && captures[1].start == SIZE_MAX &&
            captures[1].end == SIZE_MAX && captures[2].start == 0 && captures[2].end == 1);
    assert (c_regex_match_captures (regex, c_string_view_from_cstr ("c"), captures, 3, &count) == 0 && count == 0);
    c_regex_free (regex);
    errno = 0;
    assert (c_regex_new (c_string_view_from_cstr ("("), &errorOffset) == NULL && errno == EILSEQ);
    errno = 0;
    assert (c_regex_new (c_string_view_from_data ("\xff", 1), &errorOffset) == NULL && errno == EILSEQ &&
            errorOffset == 0);
}

int main (void)
{
    test_regex ();
    return 0;
}
