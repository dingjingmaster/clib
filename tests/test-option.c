#include <clib/memory.h>
#include <clib/option.h>
#include <clib/string-util.h>
#include <clib/system-info.h>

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

static bool option_group_callback (COptionGroup* group, void* userData)
{
    int* calls = userData;
    assert (group != NULL);
    ++*calls;
    return true;
}

typedef struct
{
    int  valueCalls;
    int  noArgCalls;
    int  optionalNullCalls;
    bool failed;
} OptionCallbackState;

static bool option_arg_callback (const char* optionName, const char* value, void* userData)
{
    OptionCallbackState* state = userData;

    if (strcmp (optionName, "--callback") == 0 && value != NULL && strcmp (value, "payload") == 0) {
        state->valueCalls++;
        return true;
    }
    if (strcmp (optionName, "-x") == 0 && value == NULL) {
        state->noArgCalls++;
        return true;
    }
    if (strcmp (optionName, "--maybe") == 0 && value == NULL) {
        state->optionalNullCalls++;
        return true;
    }
    state->failed = true;
    return false;
}

static const char* translate_option_text (const char* text, void* userData)
{
    (void)userData;
    if (strcmp (text, "summary") == 0)
        return "translated summary";
    if (strcmp (text, "Output") == 0)
        return "Translated Output";
    if (strcmp (text, " BOOLEAN") == 0)
        return " BOOL";
    return text;
}

static void test_context (void)
{
    bool            verbose = false;
    bool            quiet = false;
    COptionContext* context;
    COptionEntry    entries[] = {
        {"verbose", 'v', C_OPTION_ARG_NONE, &verbose, C_OPTION_FLAG_NONE, NULL, NULL},
        {"quiet", 'q', C_OPTION_ARG_NONE, &quiet, C_OPTION_FLAG_NONE, NULL, NULL},
    };
    char*  help;
    bool   called = false;
    char   arg0[] = "app";
    char   arg1[] = "-v";
    char*  arguments[] = {arg0, arg1, NULL};
    char** argumentPointer = arguments;
    int    argumentCount = 2;

    context = c_option_context_new ("context summary");
    assert (context != NULL && strcmp (c_option_context_get_summary (context), "context summary") == 0);
    assert (c_option_context_set_summary (context, "changed summary") == 0);
    assert (strcmp (c_option_context_get_summary (context), "changed summary") == 0);
    assert (c_option_context_set_summary (context, NULL) == 0);
    assert (c_option_context_get_summary (context) == NULL);
    assert (c_option_context_set_summary (context, "context summary") == 0);
    errno = 0;
    assert (c_option_context_set_summary (NULL, "unused") == -1 && errno == EINVAL);
    assert (c_option_context_get_help_enabled (context));
    assert (!c_option_context_get_help_enabled (NULL));
    assert (c_option_context_set_help_enabled (context, false) == 0);
    assert (!c_option_context_get_help_enabled (context));
    assert (c_option_context_get_help (context, &help) == 0 && strcmp (help, "context summary\n") == 0);
    c_free (help);
    assert (c_option_context_set_help_enabled (context, true) == 0);
    assert (c_option_context_get_help_enabled (context));
    errno = 0;
    assert (c_option_context_set_help_enabled (NULL, true) == -1 && errno == EINVAL);
    assert (c_option_context_get_description (context) == NULL);
    assert (c_option_context_set_description (context, "context description") == 0);
    assert (strcmp (c_option_context_get_description (context), "context description") == 0);
    assert (c_option_context_add_entries (context, entries, 2) == 0);
    assert (c_option_context_set_callback (context, check_callback, &called) == 0);
    assert (c_option_context_get_help (context, &help) == 0 &&
            strcmp (help, "context summary\nHelp Options:\n  -h, --help  Show help options\n  -v, --verbose\n  -q, "
                          "--quiet\ncontext description\n") == 0);
    c_free (help);
    assert (c_system_set_program_name (NULL) == 0);
    arguments[0] = "/tmp/clib-option";
    assert (c_option_context_parse (context, &argumentCount, &argumentPointer, false) == 0 && verbose && called &&
            argumentCount == 1);
    assert (c_system_get_program_name (&help) == 0 && strcmp (help, "clib-option") == 0);
    c_free (help);
    arguments[0] = arg0;
    errno = 0;
    assert (c_option_context_parse (context, &argumentCount, &argumentPointer, false) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_option_context_set_summary (context, "late summary") == -1 && errno == EINVAL);
    c_option_context_free (context);

    context = c_option_context_new (NULL);
    {
        COptionEntry helpEntry = {"human", 'h', C_OPTION_ARG_NONE, NULL, C_OPTION_FLAG_NONE, NULL, NULL};
        assert (context != NULL);
        assert (c_option_context_add_entries (context, &helpEntry, 1) == 0);
        assert (c_option_context_get_help (context, &help) == 0 &&
                strstr (help, "  -?, --help  Show help options\n") != NULL);
        c_free (help);
    }
    c_option_context_free (context);

    context = c_option_context_new (NULL);
    assert (context != NULL);
    assert (c_option_context_add_entries (context, entries, 2) == 0);
    assert (c_option_context_set_ignore_unknown_options (context, true) == 0);
    assert (c_system_set_program_name ("pre-set-option") == 0);
    {
        char   unknown[] = "--unknown";
        char*  strv[] = {arg0, unknown, arg1, NULL};
        char** strvPointer = strv;
        verbose = false;
        assert (c_option_context_parse_strv (context, &strvPointer) == 0 && verbose && strv[1] == unknown &&
                strv[2] == NULL);
        assert (c_system_get_program_name (&help) == 0 && strcmp (help, "pre-set-option") == 0);
        c_free (help);
    }
    assert (c_system_set_program_name (NULL) == 0);
    c_option_context_free (context);

    context = c_option_context_new (NULL);
    assert (context != NULL);
    assert (c_option_context_add_entries (context, entries, 2) == 0);
    assert (c_option_context_set_strict_posix (context, true) == 0);
    {
        char   rest[] = "rest";
        char*  strv[] = {arg0, rest, arg1, NULL};
        char** strvPointer = strv;
        verbose = false;
        assert (c_option_context_parse_strv (context, &strvPointer) == 0 && !verbose && strv[1] == rest &&
                strv[2] == arg1 && strv[3] == NULL);
    }
    c_option_context_free (context);
}

static void test_group_help (void)
{
    COptionContext* context = c_option_context_new ("summary");
    COptionEntry    entries[] = {
        {"quiet", 'q', C_OPTION_ARG_NONE, NULL, C_OPTION_FLAG_NONE, "be quiet", NULL},
        {"hidden", 0, C_OPTION_ARG_NONE, NULL, C_OPTION_FLAG_HIDDEN, "hidden option", NULL},
        {"old", 0, C_OPTION_ARG_NONE, NULL, C_OPTION_FLAG_DEPRECATED, "old option", NULL},
        {"output", 'o', C_OPTION_ARG_STRING, NULL, C_OPTION_FLAG_NONE, "write output", "PATH"},
        {"mode", 'm', C_OPTION_ARG_STRING, NULL, C_OPTION_FLAG_OPTIONAL_ARG, "set mode", "MODE"},
        {"main-output", 0, C_OPTION_ARG_NONE, NULL, C_OPTION_FLAG_IN_MAIN, "show output controls", NULL},
    };
    char* help;
    assert (context != NULL);
    assert (c_option_context_add_group (context, "Output", entries, 6) == 0);
    assert (c_option_context_set_translate_func (context, translate_option_text, NULL) == 0);
    assert (c_option_context_get_help (context, &help) == 0);
    assert (strcmp (help,
                    "translated summary\nHelp Options:\n  -h, --help  Show help options\n    --help-all  Show all help "
                    "options\n    --main-output  show output controls\nTranslated Output:\n  -q, "
                    "--quiet  be quiet\n    --old (deprecated)  old option\n  -o, --output PATH  write output\n  -m, "
                    "--mode [MODE]  set mode\n") == 0);
    c_free (help);
    c_option_context_free (context);
}

static void test_optional_argument (void)
{
    char*        mode = NULL;
    COptionEntry entries[] = {
        {"mode", 'm', C_OPTION_ARG_STRING, &mode, C_OPTION_FLAG_OPTIONAL_ARG, NULL, "MODE"},
    };

    {
        char   arg0[] = "app";
        char   arg1[] = "--mode=auto";
        char*  arguments[] = {arg0, arg1, NULL};
        char** argumentPointer = arguments;
        int    argumentCount = 2;

        assert (c_option_parse (&argumentCount, &argumentPointer, entries, 1, false) == 0);
        assert (mode != NULL && strcmp (mode, "auto") == 0);
        assert (argumentCount == 1);
    }
    c_free (mode);
    mode = c_strdup ("default");
    assert (mode != NULL);
    {
        char   arg0[] = "app";
        char   arg1[] = "--mode";
        char   arg2[] = "file.txt";
        char*  arguments[] = {arg0, arg1, arg2, NULL};
        char** argumentPointer = arguments;
        int    argumentCount = 3;

        assert (c_option_parse (&argumentCount, &argumentPointer, entries, 1, false) == 0);
        assert (mode != NULL && strcmp (mode, "default") == 0);
        assert (argumentCount == 2 && arguments[1] == arg2);
    }
    c_free (mode);
    mode = NULL;
    {
        char   arg0[] = "app";
        char   arg1[] = "-mmanual";
        char*  arguments[] = {arg0, arg1, NULL};
        char** argumentPointer = arguments;
        int    argumentCount = 2;

        assert (c_option_parse (&argumentCount, &argumentPointer, entries, 1, false) == 0);
        assert (mode != NULL && strcmp (mode, "manual") == 0);
        assert (argumentCount == 1);
    }
    c_free (mode);
    mode = c_strdup ("short-default");
    assert (mode != NULL);
    {
        char   arg0[] = "app";
        char   arg1[] = "-m";
        char   arg2[] = "file.txt";
        char*  arguments[] = {arg0, arg1, arg2, NULL};
        char** argumentPointer = arguments;
        int    argumentCount = 3;

        assert (c_option_parse (&argumentCount, &argumentPointer, entries, 1, false) == 0);
        assert (mode != NULL && strcmp (mode, "short-default") == 0);
        assert (argumentCount == 2 && arguments[1] == arg2);
    }
    c_free (mode);
}

static void test_callback_argument (void)
{
    OptionCallbackState state = {0};
    COptionArgFunc      callback = option_arg_callback;
    COptionEntry        entries[] = {
        {"callback", 'C', C_OPTION_ARG_CALLBACK, &callback, C_OPTION_FLAG_NONE, NULL, "VALUE"},
        {"execute", 'x', C_OPTION_ARG_CALLBACK, &callback, C_OPTION_FLAG_NO_ARG, NULL, NULL},
        {"maybe", 'm', C_OPTION_ARG_CALLBACK, &callback, C_OPTION_FLAG_OPTIONAL_ARG, NULL, "VALUE"},
    };
    char   arg0[] = "app";
    char   arg1[] = "--callback";
    char   arg2[] = "payload";
    char   arg3[] = "-x";
    char   arg4[] = "--maybe";
    char*  arguments[] = {arg0, arg1, arg2, arg3, arg4, NULL};
    char** argumentPointer = arguments;
    int    argumentCount = 5;

    assert (c_option_parse_with_data (&argumentCount, &argumentPointer, entries, 3, false, &state) == 0);
    assert (state.valueCalls == 1 && state.noArgCalls == 1 && state.optionalNullCalls == 1 && !state.failed);
    assert (argumentCount == 1);
}

static void test_option_group_object (void)
{
    COptionContext*     context = c_option_context_new ("groups");
    COptionGroup*       group = c_option_group_new ("Advanced");
    COptionGroup*       mainGroup = c_option_group_new ("Main");
    bool                debug = false;
    bool                quiet = false;
    int                 calls = 0;
    COptionEntry        debugEntry = {"debug", 'd', C_OPTION_ARG_NONE, &debug, C_OPTION_FLAG_NONE, NULL, NULL};
    COptionEntry        quietEntry = {"quiet", 'q', C_OPTION_ARG_NONE, &quiet, C_OPTION_FLAG_NONE, NULL, NULL};
    char                arg0[] = "app";
    char                arg1[] = "--debug";
    char                arg2[] = "-q";
    char*               arguments[] = {arg0, arg1, arg2, NULL};
    char**              argumentPointer = arguments;
    int                 argumentCount = 3;
    char*               help;
    char*               filename = NULL;
    char**              filenames = NULL;
    const COptionGroup* currentMainGroup;

    assert (context != NULL);
    assert (group != NULL);
    assert (mainGroup != NULL);
    assert (c_option_context_get_main_group (context) == NULL);
    assert (strcmp (c_option_group_get_title (group), "Advanced") == 0);
    assert (c_option_group_add_entries (group, &debugEntry, 1) == 0);
    assert (c_option_group_set_parse_hooks (group, option_group_callback, option_group_callback, &calls) == 0);
    assert (c_option_group_add_entries (mainGroup, &quietEntry, 1) == 0);
    assert (c_option_group_set_parse_hooks (mainGroup, option_group_callback, option_group_callback, &calls) == 0);
    assert (c_option_context_add_option_group (context, group) == 0);
    assert (c_option_context_set_main_group (context, mainGroup) == 0);
    currentMainGroup = c_option_context_get_main_group (context);
    assert (currentMainGroup != NULL && strcmp (c_option_group_get_title (currentMainGroup), "Main") == 0);
    assert (c_option_context_get_help (context, &help) == 0 &&
            strcmp (help, "groups\nHelp Options:\n  -h, --help  Show help options\n    --help-all  Show all help "
                          "options\nAdvanced:\n  -d, --debug\n  -q, --quiet\n") == 0);
    c_free (help);
    {
        COptionContext* filenameContext = c_option_context_new ("files");
        COptionEntry    filenameEntries[] = {
            {"file", 'f', C_OPTION_ARG_FILENAME, &filename, C_OPTION_FLAG_NONE, "input file", NULL},
            {"include", 'I', C_OPTION_ARG_FILENAME_ARRAY, &filenames, C_OPTION_FLAG_NONE, "include path", "PATH"},
        };

        assert (filenameContext != NULL);
        assert (c_option_context_add_entries (filenameContext, filenameEntries, 2) == 0);
        assert (c_option_context_get_help (filenameContext, &help) == 0 && strstr (help, "--file FILENAME") != NULL &&
                strstr (help, "--include PATH") != NULL);
        c_free (help);
        c_option_context_free (filenameContext);
    }
    assert (c_option_context_parse (context, &argumentCount, &argumentPointer, false) == 0);
    assert (debug && quiet && argumentCount == 1 && calls == 4);
    c_option_context_free (context);
}

int main (void)
{
    bool     verbose = false;
    int64_t  number = 0;
    char*    name = NULL;
    bool     enabled = false;
    double   ratio = 0.0;
    int32_t  count = 0;
    uint64_t size = 0;
    uint32_t port = 0;
    char**   tags = NULL;
    char*    filename = NULL;
    char**   filenames = NULL;
    assert (c_option_error_quark () != 0);
    char         arg0[] = "app";
    char         arg1[] = "-v";
    char         arg2[] = "--number=42";
    char         arg3[] = "--name";
    char         arg4[] = "demo";
    char         arg5[] = "rest";
    char         arg6[] = "--enabled=false";
    char         arg7[] = "--ratio=1.25";
    char         arg8[] = "--count=-7";
    char         arg9[] = "--tag=one";
    char         arg10[] = "--tag";
    char         arg11[] = "two";
    char         arg12[] = "--size=18446744073709551615";
    char         arg13[] = "--port=65535";
    char         arg14[] = "--file";
    char         arg15[] = "input.txt";
    char         arg16[] = "--include=inc1";
    char         arg17[] = "--include";
    char         arg18[] = "inc2";
    char*        arguments[] = {arg0,  arg1,  arg2,  arg3,  arg4,  arg5,  arg6,  arg7,  arg8,  arg9,
                                arg10, arg11, arg12, arg13, arg14, arg15, arg16, arg17, arg18, NULL};
    COptionEntry entries[] = {
        {"verbose", 'v', C_OPTION_ARG_NONE, &verbose, C_OPTION_FLAG_NONE, NULL, NULL},
        {"number", 'n', C_OPTION_ARG_INT64, &number, C_OPTION_FLAG_NONE, NULL, NULL},
        {"name", 'N', C_OPTION_ARG_STRING, &name, C_OPTION_FLAG_NONE, NULL, NULL},
        {"enabled", 'e', C_OPTION_ARG_BOOLEAN, &enabled, C_OPTION_FLAG_NONE, NULL, NULL},
        {"ratio", 'r', C_OPTION_ARG_DOUBLE, &ratio, C_OPTION_FLAG_NONE, NULL, NULL},
        {"count", 'c', C_OPTION_ARG_INT32, &count, C_OPTION_FLAG_NONE, NULL, NULL},
        {"tag", 't', C_OPTION_ARG_STRING_ARRAY, &tags, C_OPTION_FLAG_NONE, NULL, NULL},
        {"size", 's', C_OPTION_ARG_UINT64, &size, C_OPTION_FLAG_NONE, NULL, NULL},
        {"port", 'p', C_OPTION_ARG_UINT32, &port, C_OPTION_FLAG_NONE, NULL, NULL},
        {"file", 'f', C_OPTION_ARG_FILENAME, &filename, C_OPTION_FLAG_NONE, NULL, NULL},
        {"include", 'I', C_OPTION_ARG_FILENAME_ARRAY, &filenames, C_OPTION_FLAG_NONE, NULL, NULL},
    };
    int    argumentCount = 19;
    char** argumentPointer = arguments;
    assert (c_option_parse (&argumentCount, &argumentPointer, entries, 11, false) == 0);
    assert (verbose && number == 42 && name != NULL && strcmp (name, "demo") == 0 && !enabled && ratio == 1.25 &&
            count == -7 && size == UINT64_MAX && port == UINT32_C (65535));
    assert (tags != NULL && strcmp (tags[0], "one") == 0 && strcmp (tags[1], "two") == 0 && tags[2] == NULL);
    assert (filename != NULL && strcmp (filename, "input.txt") == 0);
    assert (filenames != NULL && strcmp (filenames[0], "inc1") == 0 && strcmp (filenames[1], "inc2") == 0 &&
            filenames[2] == NULL);
    assert (argumentCount == 2 && strcmp (arguments[1], "rest") == 0);
    c_free (name);
    c_free (filename);
    c_strv_free (tags, 2);
    c_strv_free (filenames, 2);
    enabled = true;
    {
        char*  booleanArguments[] = {arg0, "--enabled", "true", NULL};
        char** booleanArgumentPointer = booleanArguments;
        int    booleanArgumentCount = 3;
        assert (c_option_parse (&booleanArgumentCount, &booleanArgumentPointer, entries, 11, false) == 0 && enabled);
    }
    {
        char*  booleanArguments[] = {arg0, "--enabled=maybe", NULL};
        char** booleanArgumentPointer = booleanArguments;
        int    booleanArgumentCount = 2;
        errno = 0;
        assert (c_option_parse (&booleanArgumentCount, &booleanArgumentPointer, entries, 11, false) == -1 &&
                errno == EINVAL);
    }
    {
        char*  doubleArguments[] = {arg0, "--ratio", "2.5", NULL};
        char** doubleArgumentPointer = doubleArguments;
        int    doubleArgumentCount = 3;
        assert (c_option_parse (&doubleArgumentCount, &doubleArgumentPointer, entries, 11, false) == 0 && ratio == 2.5);
    }
    {
        char*  integerArguments[] = {arg0, "--count=2147483648", NULL};
        char** integerArgumentPointer = integerArguments;
        int    integerArgumentCount = 2;
        errno = 0;
        assert (c_option_parse (&integerArgumentCount, &integerArgumentPointer, entries, 11, false) == -1 &&
                errno == ERANGE && count == -7);
    }
    {
        char*  unsignedArguments[] = {arg0, "--size=-1", NULL};
        char** unsignedArgumentPointer = unsignedArguments;
        int    unsignedArgumentCount = 2;
        errno = 0;
        assert (c_option_parse (&unsignedArgumentCount, &unsignedArgumentPointer, entries, 11, false) == -1 &&
                errno == EINVAL && size == UINT64_MAX);
    }
    {
        char*  wideArguments[] = {arg0, "--port=4294967296", NULL};
        char** wideArgumentPointer = wideArguments;
        int    wideArgumentCount = 2;
        errno = 0;
        assert (c_option_parse (&wideArgumentCount, &wideArgumentPointer, entries, 11, false) == -1 &&
                errno == ERANGE && port == UINT32_C (65535));
    }
    {
        char*  unknownArguments[] = {arg0, "--unknown", NULL};
        char** unknownPointer = unknownArguments;
        int    unknownCount = 2;
        errno = 0;
        assert (c_option_parse (&unknownCount, &unknownPointer, entries, 11, false) == -1 && errno == EINVAL &&
                unknownCount == 2 && unknownPointer == unknownArguments);
        assert (c_option_parse (&unknownCount, &unknownPointer, entries, 11, true) == 0 && unknownCount == 2 &&
                unknownPointer == unknownArguments);
    }
    {
        bool         enabledByDefault = true;
        char*        restValues[] = {arg0, "--disable", "input.txt", "--", "--literal", NULL};
        char**       restPointer = restValues;
        char**       remaining = NULL;
        int          restCount = 5;
        COptionEntry remainingEntries[] = {
            {"disable", 'd', C_OPTION_ARG_NONE, &enabledByDefault, C_OPTION_FLAG_REVERSE, "disable feature", NULL},
            {C_OPTION_REMAINING, 0, C_OPTION_ARG_STRING_ARRAY, &remaining, C_OPTION_FLAG_NONE, "remaining args", NULL},
        };

        assert (c_option_parse (&restCount, &restPointer, remainingEntries, 2, false) == 0);
        assert (!enabledByDefault);
        assert (restCount == 1);
        assert (remaining != NULL && strcmp (remaining[0], "input.txt") == 0 &&
                strcmp (remaining[1], "--literal") == 0 && remaining[2] == NULL);
        c_strfreev (remaining);
    }
    test_context ();
    test_group_help ();
    test_optional_argument ();
    test_callback_argument ();
    test_option_group_object ();
    return 0;
}
