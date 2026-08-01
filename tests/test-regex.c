#include <assert.h>
#include <errno.h>
#include <string.h>

#include <clib/regex.h>

static void test_regex (void)
{
    CRegex* regex;
    bool    matched;
    size_t  errorOffset;

    regex = c_regex_new (c_string_view_from_cstr ("^(hello|你好)$"), &errorOffset);
    assert (regex != NULL && errorOffset == strlen ("^(hello|你好)$"));
    assert (c_regex_match (regex, c_string_view_from_cstr ("你好"), &matched) == 0 && matched);
    assert (c_regex_match (regex, c_string_view_from_cstr ("world"), &matched) == 0 && !matched);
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
