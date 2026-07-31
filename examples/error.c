#include <clib/clib.h>

#include <errno.h>
#include <stdio.h>

static int c_example_open_resource (const char* path, CError** error)
{
    CErrorDomain domain = c_quark_from_static_string ("clib-example-error");
    int          savedError = 0;

    if (domain == C_QUARK_INVALID) {
        return -1;
    }
    if (path != NULL) {
        return 0;
    }

    savedError = EINVAL;
    if (c_error_set (error, domain, 1, "resource path must not be NULL") != 0) {
        return -1;
    }

    errno = savedError;
    return -1;
}

int main (void)
{
    CError*     error = NULL;
    const char* detail = NULL;

    if (c_example_open_resource (NULL, &error) != -1) {
        return 1;
    }

    detail = error == NULL ? "detail unavailable" : c_error_message (error);
    fprintf (stderr, "open failed: errno=%d, detail=%s\n", errno, detail);
    c_error_clear (&error);
    return 0;
}
