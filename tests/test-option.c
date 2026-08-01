#include <clib/memory.h>
#include <clib/option.h>

#include <assert.h>
#include <stdint.h>
#include <string.h>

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
    return 0;
}
