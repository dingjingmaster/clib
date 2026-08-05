#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

int main (void)
{
    const char* values[] = {"one", "", "three"};
    const char* concatValues[] = {"left", "right", NULL};
    const char* equalValues[] = {"one", "", "three", NULL};
    char        stpcpyBuffer[16];
    char*       stpcpyEnd;
    char*       copy;
    char*       joined;
    char**      split;
    char**      vectorCopy;
    size_t      count = 99;

    copy = c_strdup ("hello");
    CHECK (copy != NULL);
    CHECK (strcmp (copy, "hello") == 0);
    free (copy);

    copy = c_strndup ("hello", 3);
    CHECK (copy != NULL);
    CHECK (strcmp (copy, "hel") == 0);
    c_free (copy);
    copy = c_strnfill (4, 'x');
    CHECK (copy != NULL);
    CHECK (strcmp (copy, "xxxx") == 0);
    c_free (copy);
    stpcpyEnd = c_stpcpy (stpcpyBuffer, "copy");
    CHECK (strcmp (stpcpyBuffer, "copy") == 0);
    CHECK (stpcpyEnd == stpcpyBuffer + 4);

    {
        int64_t  signedValue;
        uint64_t unsignedValue;
        copy = c_str_escape ("a\n\\b", true);
        CHECK (copy != NULL && strcmp (copy, "\"a\\n\\\\b\"") == 0);
        c_free (copy);
        CHECK (c_str_parse_int64 ("-42", 10, &signedValue) == 0 && signedValue == -42);
        CHECK (c_str_parse_uint64 ("0xff", 0, &unsignedValue) == 0 && unsignedValue == 255);
    }

    CHECK (c_str_equal ("same", "same"));
    CHECK (!c_str_equal ("same", "other"));
    CHECK (c_str_compare ("a", "b") < 0);
    CHECK (c_ascii_strcasecmp ("AbC", "aBc") == 0);
    CHECK (c_ascii_strncasecmp ("AbCd", "aBcX", 3) == 0);
    CHECK (c_ascii_strncasecmp ("AbCd", "aBcX", 4) < 0);
    CHECK (c_str_hash ("same") == c_str_hash ("same"));
    CHECK (c_str_has_prefix ("prefix-value", "prefix"));
    CHECK (!c_str_has_prefix ("value", "prefix"));
    CHECK (c_str_has_suffix ("value.txt", ".txt"));
    CHECK (!c_str_has_suffix ("value.txt", ".bin"));
    CHECK (c_str_is_ascii ("ascii"));
    CHECK (!c_str_is_ascii ("utf8-\xC3\xA9"));

    split = c_str_split ("a::b:", ":", 0, &count);
    CHECK (split != NULL);
    CHECK (count == 4);
    CHECK (strcmp (split[0], "a") == 0);
    CHECK (strcmp (split[1], "") == 0);
    CHECK (strcmp (split[2], "b") == 0);
    CHECK (strcmp (split[3], "") == 0);
    CHECK (split[4] == NULL);
    c_strv_free (split, count);

    split = c_str_split ("a:b:c", ":", 2, &count);
    CHECK (split != NULL);
    CHECK (count == 2);
    CHECK (strcmp (split[0], "a") == 0);
    CHECK (strcmp (split[1], "b:c") == 0);
    c_strv_free (split, count);

    joined = c_str_join ("-", values, 3);
    CHECK (joined != NULL);
    CHECK (strcmp (joined, "one--three") == 0);
    c_free (joined);
    joined = c_strjoinv (":", concatValues);
    CHECK (joined != NULL);
    CHECK (strcmp (joined, "left:right") == 0);
    c_free (joined);
    joined = c_strconcat ("left", "-", "right", NULL);
    CHECK (joined != NULL);
    CHECK (strcmp (joined, "left-right") == 0);
    c_free (joined);

    vectorCopy = c_strv_copy (values, 3);
    CHECK (vectorCopy != NULL);
    CHECK (vectorCopy[3] == NULL);
    CHECK (strcmp (vectorCopy[2], "three") == 0);
    CHECK (c_strv_length ((const char* const*)vectorCopy) == 3);
    CHECK (c_strv_contains ((const char* const*)vectorCopy, ""));
    CHECK (!c_strv_contains ((const char* const*)vectorCopy, "missing"));
    CHECK (c_strv_equal ((const char* const*)vectorCopy, equalValues));
    c_strfreev (vectorCopy);
    vectorCopy = NULL;
    vectorCopy = c_strdupv (equalValues);
    CHECK (vectorCopy != NULL);
    CHECK (c_strv_equal ((const char* const*)vectorCopy, equalValues));
    c_strfreev (vectorCopy);
    vectorCopy = NULL;
    vectorCopy = c_strv_copy (values, 3);
    CHECK (vectorCopy != NULL);
    c_strv_free (vectorCopy, 3);
    split = c_str_split_set ("a,b;c", ",;", 0, &count);
    CHECK (split != NULL && count == 3 && strcmp (split[1], "b") == 0);
    c_strv_free (split, count);
    copy = c_str_strip (" \tvalue\n", NULL);
    CHECK (copy != NULL && strcmp (copy, "value") == 0);
    c_free (copy);
    copy = c_str_chug (" \tvalue\n", NULL);
    CHECK (copy != NULL && strcmp (copy, "value\n") == 0);
    c_free (copy);
    copy = c_str_chomp (" \tvalue\n", NULL);
    CHECK (copy != NULL && strcmp (copy, " \tvalue") == 0);
    c_free (copy);
    copy = c_str_ascii_down ("AbC-1");
    CHECK (copy != NULL && strcmp (copy, "abc-1") == 0);
    c_free (copy);
    copy = c_str_ascii_up ("AbC-1");
    CHECK (copy != NULL && strcmp (copy, "ABC-1") == 0);
    c_free (copy);

    errno = 0;
    CHECK (c_str_split ("value", "", 0, &count) == NULL);
    CHECK (errno == EINVAL);
    errno = 0;
    CHECK (c_str_join (",", NULL, 1) == NULL);
    CHECK (errno == EINVAL);
    joined = c_str_join (",", NULL, 0);
    CHECK (joined != NULL);
    CHECK (joined[0] == '\0');
    c_free (joined);

    return 0;
}
