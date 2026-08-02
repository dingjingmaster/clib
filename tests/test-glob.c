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

static void test_glob_pattern (void)
{
    CGlobPattern* pattern;
    CGlobPattern* copy;
    bool          matched;

    pattern = c_glob_pattern_new (c_string_view_from_cstr ("a*[0-9]"));
    assert (pattern != NULL);
    copy = c_glob_pattern_copy (pattern);
    assert (copy != NULL && c_glob_pattern_equal (pattern, copy));
    assert (c_glob_pattern_match (pattern, c_string_view_from_cstr ("abc7"), &matched) == 0 && matched);
    assert (c_glob_pattern_match (pattern, c_string_view_from_cstr ("abcx"), &matched) == 0 && !matched);
    c_glob_pattern_free (copy);
    c_glob_pattern_free (pattern);
    errno = 0;
    assert (c_glob_pattern_new (c_string_view_from_cstr ("[z-a]")) == NULL && errno == EILSEQ);
}

int main (void)
{
    test_glob_match ();
    test_glob_pattern ();
    return 0;
}
