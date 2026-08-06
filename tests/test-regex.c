#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <clib/memory.h>
#include <clib/regex.h>
#include <clib/string-util.h>

static void test_regex (void)
{
    CRegex*       regex;
    CRegexCapture captures[3];
    bool          matched;
    size_t        count;
    size_t        errorOffset;

    regex = c_regex_new (c_string_view_from_cstr ("^(hello|你好)$"), &errorOffset);
    assert (regex != NULL && errorOffset == strlen ("^(hello|你好)$"));
    assert (c_string_view_equal (c_regex_get_pattern (regex), c_string_view_from_cstr ("^(hello|你好)$")));
    assert (c_regex_get_capture_count (regex) == 1);
    assert (c_regex_match (regex, c_string_view_from_cstr ("你好"), &matched) == 0 && matched);
    assert (c_regex_match (regex, c_string_view_from_cstr ("world"), &matched) == 0 && !matched);
    errno = 0;
    assert (c_regex_match_captures (regex, c_string_view_from_cstr ("你好"), NULL, 0, &count) == -1 &&
            errno == ERANGE && count == 2);
    c_regex_free (regex);

    regex = c_regex_new (c_string_view_from_cstr ("a"), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_match_from (regex, c_string_view_from_cstr ("ba"), 1, &matched) == 0 && matched);
    assert (c_regex_match_from (regex, c_string_view_from_cstr ("ba"), 2, &matched) == 0 && !matched);
    errno = 0;
    assert (c_regex_match_from (regex, c_string_view_from_cstr ("éa"), 1, &matched) == -1 && errno == EILSEQ);
    c_regex_free (regex);

    regex = c_regex_new (c_string_view_from_cstr ("(a)"), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_match_captures_from (regex, c_string_view_from_cstr ("ba"), 1, captures, 2, &count) == 0 &&
            count == 2 && captures[0].start == 1 && captures[0].end == 2 && captures[1].start == 1 &&
            captures[1].end == 2);
    c_regex_free (regex);

    regex = c_regex_new (c_string_view_from_cstr ("^(?<first>a)?(?<second>b)$"), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_get_string_number (regex, c_string_view_from_cstr ("first"), &count) == 0 && count == 1);
    count = 42;
    errno = 0;
    assert (c_regex_get_string_number (regex, c_string_view_from_cstr ("missing"), &count) == -1 && errno == ENOENT &&
            count == 42);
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

static void test_regex_match_info (void)
{
    CRegex*          regex;
    CRegexMatchInfo* info;
    CRegexCapture    capture;
    CStringView      value;
    char*            owned;
    char**           all;
    size_t           allCount;
    size_t           errorOffset;
    size_t           start;
    size_t           end;

    regex = c_regex_new (c_string_view_from_cstr ("^(?<first>a)?(?<second>b)$"), &errorOffset);
    assert (regex != NULL);
    info = c_regex_match_info_new (regex, c_string_view_from_cstr ("b"));
    assert (info != NULL && c_regex_match_info_has_match (info) && c_regex_match_info_count (info) == 3);
    assert (c_string_view_equal (c_regex_match_info_get_subject (info), c_string_view_from_cstr ("b")));
    assert (c_regex_match_info_get_capture (info, 2, &capture, &value) == 0 && capture.start == 0 && capture.end == 1 &&
            c_string_view_equal (value, c_string_view_from_cstr ("b")));
    assert (c_regex_match_info_get_capture (info, 1, &capture, &value) == 0 && capture.start == SIZE_MAX &&
            capture.end == SIZE_MAX && value.size == 0);
    assert (c_regex_match_info_get_named_capture (info, c_string_view_from_cstr ("second"), &capture, &value) == 0 &&
            c_string_view_equal (value, c_string_view_from_cstr ("b")));
    assert (c_regex_match_info_get_named_capture (info, c_string_view_from_cstr ("first"), &capture, &value) == 0 &&
            capture.start == SIZE_MAX && value.size == 0);
    assert (c_regex_match_info_fetch_pos (info, 2, &start, &end) == 0 && start == 0 && end == 1);
    assert (c_regex_match_info_fetch_pos (info, 1, &start, &end) == 0 && start == SIZE_MAX && end == SIZE_MAX);
    assert (c_regex_match_info_fetch_named_pos (info, c_string_view_from_cstr ("second"), &start, &end) == 0 &&
            start == 0 && end == 1);
    assert (c_regex_match_info_fetch (info, 2, &owned) == 0 && strcmp (owned, "b") == 0);
    c_free (owned);
    assert (c_regex_match_info_fetch (info, 1, &owned) == 0 && strcmp (owned, "") == 0);
    c_free (owned);
    assert (c_regex_match_info_fetch_named (info, c_string_view_from_cstr ("second"), &owned) == 0 &&
            strcmp (owned, "b") == 0);
    c_free (owned);
    assert (c_regex_match_info_fetch_all (info, &all, &allCount) == 0 && allCount == 3 && strcmp (all[0], "b") == 0 &&
            strcmp (all[1], "") == 0 && strcmp (all[2], "b") == 0 && all[3] == NULL);
    c_strv_free (all, allCount);
    assert (c_regex_match_info_fetch_all (info, &all, NULL) == 0 && c_strv_length ((const char* const*)all) == 3 &&
            strcmp (all[0], "b") == 0 && strcmp (all[1], "") == 0 && strcmp (all[2], "b") == 0);
    c_strfreev (all);
    assert (c_regex_match_info_expand_references (info,
                                                  c_string_view_from_cstr ("whole=\\0 named=\\g{second} "
                                                                           "missing=\\g{first}"),
                                                  &owned) == 0 &&
            strcmp (owned, "whole=b named=b missing=") == 0);
    c_free (owned);
    owned = (char*)0x1;
    errno = 0;
    assert (c_regex_match_info_expand_references (info, c_string_view_from_cstr ("bad=\\g{missing}"), &owned) == -1 &&
            errno == EINVAL && owned == (char*)0x1);
    errno = 0;
    assert (c_regex_match_info_get_named_capture (info, c_string_view_from_cstr ("missing"), &capture, &value) == -1 &&
            errno == ENOENT);
    errno = 0;
    assert (c_regex_match_info_fetch_named (info, c_string_view_from_cstr ("missing"), &owned) == -1 &&
            errno == ENOENT);
    start = 11;
    end = 22;
    errno = 0;
    assert (c_regex_match_info_fetch_pos (info, 0, NULL, &end) == -1 && errno == EINVAL && start == 11 && end == 22);
    c_regex_match_info_free (info);
    info = c_regex_match_info_new (regex, c_string_view_from_cstr ("c"));
    assert (info != NULL && !c_regex_match_info_has_match (info) && c_regex_match_info_count (info) == 0);
    assert (c_string_view_equal (c_regex_match_info_get_subject (info), c_string_view_from_cstr ("c")));
    errno = 0;
    assert (c_regex_match_info_expand_references (info, c_string_view_from_cstr ("\\0"), &owned) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_regex_match_info_fetch (info, 0, &owned) == -1 && errno == EINVAL);
    c_regex_match_info_free (info);
    c_regex_free (regex);
}

static void test_regex_match_info_next (void)
{
    CRegex*          regex;
    CRegexMatchInfo* info;
    CRegexCapture    capture;
    CStringView      value;
    bool             matched;
    size_t           errorOffset;

    regex = c_regex_new (c_string_view_from_cstr ("a"), &errorOffset);
    assert (regex != NULL);
    info = c_regex_match_info_new (regex, c_string_view_from_cstr ("aba"));
    c_regex_free (regex);
    assert (info != NULL && c_regex_match_info_next (info, &matched) == 0 && matched);
    assert (c_regex_match_info_get_capture (info, 0, &capture, &value) == 0 &&
            c_string_view_equal (value, c_string_view_from_cstr ("a")) && capture.start == 2);
    assert (c_regex_match_info_next (info, &matched) == 0 && !matched);
    c_regex_match_info_free (info);

    regex = c_regex_new (c_string_view_from_cstr ("a"), &errorOffset);
    assert (regex != NULL);
    info = c_regex_match_info_new_from (regex, c_string_view_from_cstr ("aba"), 1);
    c_regex_free (regex);
    assert (info != NULL && c_regex_match_info_has_match (info));
    assert (c_regex_match_info_get_capture (info, 0, &capture, &value) == 0 &&
            c_string_view_equal (value, c_string_view_from_cstr ("a")) && capture.start == 2);
    assert (c_regex_match_info_next (info, &matched) == 0 && !matched);
    c_regex_match_info_free (info);
}

static void test_regex_replace_split (void)
{
    CRegex* regex;
    char*   result;
    char**  values;
    size_t  count;
    size_t  replacements;
    size_t  errorOffset;
    bool    hasReferences;

    regex = c_regex_new (c_string_view_from_cstr ("[,;]+"), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_check_replacement (c_string_view_from_cstr ("literal"), &hasReferences) == 0 && !hasReferences);
    assert (c_regex_check_replacement (c_string_view_from_cstr ("\\0-\\g{word}"), &hasReferences) == 0 &&
            hasReferences);
    hasReferences = false;
    errno = 0;
    assert (c_regex_check_replacement (c_string_view_from_cstr ("\\g{"), &hasReferences) == -1 && errno == EINVAL &&
            !hasReferences);
    assert (c_regex_replace (regex, c_string_view_from_cstr ("a,b;c"), c_string_view_from_cstr ("|"), &result,
                             &replacements) == 0 &&
            strcmp (result, "a|b|c") == 0 && replacements == 2);
    c_free (result);
    assert (c_regex_split (regex, c_string_view_from_cstr ("a,b;c"), &values, &count) == 0 && count == 3 &&
            strcmp (values[0], "a") == 0 && strcmp (values[1], "b") == 0 && strcmp (values[2], "c") == 0);
    c_strv_free (values, count);
    assert (c_regex_split (regex, c_string_view_from_cstr ("a,b;c"), &values, NULL) == 0 &&
            c_strv_length ((const char* const*)values) == 3 && strcmp (values[0], "a") == 0 &&
            strcmp (values[1], "b") == 0 && strcmp (values[2], "c") == 0);
    c_strfreev (values);
    assert (c_regex_split_from (regex, c_string_view_from_cstr ("a,b;c"), 2, &values, &count) == 0 && count == 2 &&
            strcmp (values[0], "b") == 0 && strcmp (values[1], "c") == 0 && values[2] == NULL);
    c_strv_free (values, count);
    assert (c_regex_split_from (regex, c_string_view_from_cstr ("a,b;c"), 5, &values, &count) == 0 && count == 1 &&
            strcmp (values[0], "") == 0 && values[1] == NULL);
    c_strv_free (values, count);
    values = (char**)0x1;
    count = 17;
    errno = 0;
    assert (c_regex_split_from (regex, c_string_view_from_cstr ("é,a"), 1, &values, &count) == -1 && errno == EILSEQ &&
            values == (char**)0x1 && count == 17);
    c_regex_free (regex);

    regex = c_regex_new (c_string_view_from_cstr ("(\\w+)-(\\w+)"), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_replace (regex, c_string_view_from_cstr ("left-right"), c_string_view_from_cstr ("\\2/\\1"),
                             &result, &replacements) == 0 &&
            strcmp (result, "right/left") == 0 && replacements == 1);
    c_free (result);
    assert (c_regex_replace_literal (regex, c_string_view_from_cstr ("left-right"), c_string_view_from_cstr ("\\2/\\1"),
                                     &result, &replacements) == 0 &&
            strcmp (result, "\\2/\\1") == 0 && replacements == 1);
    c_free (result);
    assert (c_regex_replace (regex, c_string_view_from_cstr ("left-right"), c_string_view_from_cstr ("\\g{2}/\\g{1}"),
                             &result, NULL) == 0 &&
            strcmp (result, "right/left") == 0);
    c_free (result);
    c_regex_free (regex);
    regex = c_regex_new (c_string_view_from_cstr ("(a)"), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_replace_from (regex, c_string_view_from_cstr ("a a"), 2, c_string_view_from_cstr ("[\\1]"), &result,
                                  &replacements) == 0 &&
            strcmp (result, "a [a]") == 0 && replacements == 1);
    c_free (result);
    assert (c_regex_replace_literal_from (regex, c_string_view_from_cstr ("a a"), 2, c_string_view_from_cstr ("[\\1]"),
                                          &result, &replacements) == 0 &&
            strcmp (result, "a [\\1]") == 0 && replacements == 1);
    c_free (result);
    result = (char*)0x1;
    errno = 0;
    assert (c_regex_replace_from (regex, c_string_view_from_cstr ("éa"), 1, c_string_view_from_cstr ("x"), &result,
                                  NULL) == -1 &&
            errno == EILSEQ && result == (char*)0x1);
    c_regex_free (regex);
    regex = c_regex_new (c_string_view_from_cstr ("(?<left>\\w+)-(?<right>\\w+)"), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_replace (regex, c_string_view_from_cstr ("left-right"),
                             c_string_view_from_cstr ("\\g{right}/\\g{left}"), &result, NULL) == 0 &&
            strcmp (result, "right/left") == 0);
    c_free (result);
    errno = 0;
    assert (c_regex_replace (regex, c_string_view_from_cstr ("left-right"), c_string_view_from_cstr ("\\g{missing}"),
                             &result, NULL) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_regex_replace (regex, c_string_view_from_cstr ("left-right"), c_string_view_from_cstr ("\\3"), &result,
                             NULL) == -1 &&
            errno == EINVAL);
    c_regex_free (regex);
}

static void test_regex_failure_outputs (void)
{
    CRegex*       regex;
    CRegexCapture capture = {11, 22};
    char**        values = (char**)0x1;
    size_t        count = 17;
    size_t        captureCount = 19;
    size_t        errorOffset;

    regex = c_regex_new (c_string_view_from_cstr ("a"), &errorOffset);
    assert (regex != NULL);
    errno = 0;
    assert (c_regex_split (regex, c_string_view_from_data ("\xff", 1), &values, &count) == -1 && errno == EILSEQ &&
            values == (char**)0x1 && count == 17);
    errno = 0;
    assert (c_regex_match_captures (regex, c_string_view_from_cstr ("a"), &capture, 0, &captureCount) == -1 &&
            errno == ERANGE && captureCount == 1 && capture.start == 11 && capture.end == 22);
    c_regex_free (regex);
}

static void test_regex_flags (void)
{
    CRegex* regex;
    bool    matched;
    size_t  errorOffset;
    regex = c_regex_new_full (c_string_view_from_cstr ("^abc$"), C_REGEX_CASELESS, &errorOffset);
    assert (regex != NULL && c_regex_match (regex, c_string_view_from_cstr ("ABC"), &matched) == 0 && matched);
    c_regex_free (regex);
    regex = c_regex_new_full (c_string_view_from_cstr ("a.b"), C_REGEX_DOTALL, &errorOffset);
    assert (regex != NULL && c_regex_match (regex, c_string_view_from_cstr ("a\nb"), &matched) == 0 && matched);
    c_regex_free (regex);
    errno = 0;
    assert (c_regex_new_full (c_string_view_from_cstr ("a"), 1u << 20, &errorOffset) == NULL && errno == EINVAL);
}

static void test_regex_escape_string (void)
{
    CRegex* regex;
    char*   pattern;
    char*   preserved = (char*)0x1;
    bool    matched;
    size_t  errorOffset;

    assert (c_regex_escape_string (c_string_view_from_cstr ("a+b.(c)[d]{e}\\f^$|?*你好"), &pattern) == 0 &&
            strcmp (pattern, "a\\+b\\.\\(c\\)\\[d\\]\\{e\\}\\\\f\\^\\$\\|\\?\\*你好") == 0);
    regex = c_regex_new (c_string_view_from_data (pattern, strlen (pattern)), &errorOffset);
    assert (regex != NULL);
    assert (c_regex_match (regex, c_string_view_from_cstr ("a+b.(c)[d]{e}\\f^$|?*你好"), &matched) == 0 && matched);
    assert (c_regex_match (regex, c_string_view_from_cstr ("aaabxcde\\f"), &matched) == 0 && !matched);
    c_regex_free (regex);
    c_free (pattern);
    pattern = preserved;
    errno = 0;
    assert (c_regex_escape_string (c_string_view_from_data ("\xff", 1), &pattern) == -1 && errno == EILSEQ &&
            pattern == preserved);
}

int main (void)
{
    test_regex ();
    test_regex_match_info ();
    test_regex_match_info_next ();
    test_regex_replace_split ();
    test_regex_failure_outputs ();
    test_regex_flags ();
    test_regex_escape_string ();
    return 0;
}
