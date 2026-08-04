#include <clib/memory.h>
#include <clib/option.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

static bool check_callback (int* argc, char*** argv, void* userData)
{
    bool* called = userData;
    *called = *argc == 1 && (*argv)[0] != NULL;
    return *called;
}

static void test_context (void)
{
    bool            verbose = false;
    COptionContext* context;
    COptionEntry    entry = {"verbose", 'v', C_OPTION_ARG_NONE, &verbose};
    char*           help;
    bool            called = false;
    char            arg0[] = "app";
    char            arg1[] = "-v";
    char*           arguments[] = {arg0, arg1, NULL};
    char**          argumentPointer = arguments;
    int             argumentCount = 2;

    context = c_option_context_new ("context summary");
    assert (context != NULL && strcmp (c_option_context_get_summary (context), "context summary") == 0);
    assert (c_option_context_add_entries (context, &entry, 1) == 0);
    assert (c_option_context_set_callback (context, check_callback, &called) == 0);
    assert (c_option_context_get_help (context, &help) == 0 &&
            strcmp (help, "context summary\n  -v, --verbose\n") == 0);
    c_free (help);
    assert (c_option_context_parse (context, &argumentCount, &argumentPointer, false) == 0 && verbose && called &&
            argumentCount == 1);
    errno = 0;
    assert (c_option_context_parse (context, &argumentCount, &argumentPointer, false) == -1 && errno == EINVAL);
    c_option_context_free (context);
}

static void test_group_help (void)
{
    COptionContext* context = c_option_context_new ("summary");
    COptionEntry    entry = {"quiet", 'q', C_OPTION_ARG_NONE, NULL};
    char*           help;
    assert (context != NULL);
    assert (c_option_context_add_group (context, "Output", &entry, 1) == 0);
    assert (c_option_context_get_help (context, &help) == 0);
    assert (strcmp (help, "summary\nOutput:\n  -q, --quiet\n") == 0);
    c_free (help);
    c_option_context_free (context);
}

int main (void)
{
    bool         verbose = false;
    int64_t      number = 0;
    char*        name = NULL;
    char         arg0[] = "app";
    char         arg1[] = "-v";
    char         arg2[] = "--number=42";
    char         arg3[] = "--name";
    char         arg4[] = "demo";
    char         arg5[] = "rest";
    char*        arguments[] = {arg0, arg1, arg2, arg3, arg4, arg5, NULL};
    COptionEntry entries[] = {
        {"verbose", 'v', C_OPTION_ARG_NONE, &verbose},
        {"number", 'n', C_OPTION_ARG_INT64, &number},
        {"name", 'N', C_OPTION_ARG_STRING, &name},
    };
    int    argumentCount = 6;
    char** argumentPointer = arguments;
    assert (c_option_parse (&argumentCount, &argumentPointer, entries, 3, false) == 0);
    assert (verbose && number == 42 && name != NULL && strcmp (name, "demo") == 0);
    assert (argumentCount == 2 && strcmp (arguments[1], "rest") == 0);
    c_free (name);
    test_context ();
    test_group_help ();
    return 0;
}
