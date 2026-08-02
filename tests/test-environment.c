#include <clib/environment.h>
#include <clib/memory.h>

#include <errno.h>
#include <string.h>

int main (void)
{
    char* value;

    errno = 0;
    if (c_environment_get (NULL) != NULL || errno != EINVAL) {
        return 1;
    }
    errno = 0;
    if (c_environment_set ("CLIB_TEST_ENV", NULL, true) != -1 || errno != EINVAL) {
        return 2;
    }
    if (c_environment_set ("CLIB_TEST_ENV", "first", true) != 0) {
        return 3;
    }
    if (c_environment_set ("CLIB_TEST_ENV", "second", false) != 0) {
        return 4;
    }
    value = c_environment_get ("CLIB_TEST_ENV");
    if (value == NULL || strcmp (value, "first") != 0) {
        c_free (value);
        return 5;
    }
    c_free (value);
    if (c_environment_set ("CLIB_TEST_ENV", "second", true) != 0) {
        return 6;
    }
    value = c_environment_get ("CLIB_TEST_ENV");
    if (value == NULL || strcmp (value, "second") != 0) {
        c_free (value);
        return 7;
    }
    c_free (value);
    if (c_environment_unset ("CLIB_TEST_ENV") != 0) {
        return 8;
    }
    errno = 0;
    if (c_environment_get ("CLIB_TEST_ENV") != NULL || errno != ENOENT) {
        return 9;
    }
    return 0;
}
