#include <assert.h>
#include <errno.h>
#include <string.h>

#include <clib/memory.h>
#include <clib/shell.h>
#include <clib/string-util.h>

static void test_shell_quote (void)
{
    char* quoted = NULL;
    char* unquoted = NULL;

    assert (c_shell_quote (c_string_view_from_cstr ("a b'c"), &quoted) == 0);
    assert (strcmp (quoted, "'a b'\\''c'") == 0);
    assert (c_shell_unquote (c_string_view_from_cstr (quoted), &unquoted) == 0);
    assert (strcmp (unquoted, "a b'c") == 0);
    c_free (quoted);
    c_free (unquoted);
}

static void test_shell_parse (void)
{
    char** argv = NULL;
    size_t argc = 0;

    assert (c_shell_parse_argv (c_string_view_from_cstr ("one 'two three' \"four\\\"five\""), &argv, &argc) == 0);
    assert (argc == 3 && strcmp (argv[0], "one") == 0 && strcmp (argv[1], "two three") == 0 &&
            strcmp (argv[2], "four\"five") == 0);
    c_strv_free (argv, argc);
    argv = NULL;
    errno = 0;
    assert (c_shell_parse_argv (c_string_view_from_cstr ("'unterminated"), &argv, &argc) == -1 && errno == EILSEQ);
    errno = 0;
    assert (c_shell_parse_argv (c_string_view_from_cstr ("   "), &argv, &argc) == -1 && errno == EINVAL);
}

int main (void)
{
    test_shell_quote ();
    test_shell_parse ();
    return 0;
}
