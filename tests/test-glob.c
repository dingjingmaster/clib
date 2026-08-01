#include <assert.h>
#include <errno.h>
#include <stdbool.h>

#include <clib/glob.h>

static void test_glob_match (void)
{
    bool matched;

    assert (c_glob_match (c_string_view_from_cstr ("a*b"), c_string_view_from_cstr ("axxxb"), &matched) == 0 &&
            matched);
    assert (c_glob_match (c_string_view_from_cstr ("a?b"), c_string_view_from_cstr ("acb"), &matched) == 0 && matched);
    assert (c_glob_match (c_string_view_from_cstr ("[a-c][!x]"), c_string_view_from_cstr ("bz"), &matched) == 0 &&
            matched);
    assert (c_glob_match (c_string_view_from_cstr ("[a-c]"), c_string_view_from_cstr ("z"), &matched) == 0 && !matched);
    assert (c_glob_match (c_string_view_from_cstr ("\\*"), c_string_view_from_cstr ("*"), &matched) == 0 && matched);
    assert (c_glob_match (c_string_view_from_cstr ("a*b"), c_string_view_from_cstr ("ac"), &matched) == 0 && !matched);
    assert (c_glob_match (c_string_view_from_cstr ("[]a]"), c_string_view_from_cstr ("]"), &matched) == 0 && matched);
    errno = 0;
    assert (c_glob_match (c_string_view_from_cstr ("[z-a]"), c_string_view_from_cstr ("a"), &matched) == -1 &&
            errno == EILSEQ);
    errno = 0;
    assert (c_glob_match (c_string_view_from_cstr ("\\"), c_string_view_from_cstr (""), &matched) == -1 &&
            errno == EILSEQ);
    assert (c_glob_match (c_string_view_from_cstr ("[a]"), c_string_view_from_cstr (""), &matched) == 0 && !matched);
    errno = 0;
    assert (c_glob_match (c_string_view_from_cstr ("["), c_string_view_from_cstr (""), &matched) == -1 &&
            errno == EILSEQ);
}

int main (void)
{
    test_glob_match ();
    return 0;
}
