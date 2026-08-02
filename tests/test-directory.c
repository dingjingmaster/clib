#include <clib/directory.h>
#include <clib/string-util.h>

#include <errno.h>

int main (void)
{
    char**      values;
    size_t      count;
    size_t      index;
    const char* createdPath = "clib-test-directory";

    c_directory_remove (createdPath);
    if (c_directory_create (createdPath) != 0 || c_directory_remove (createdPath) != 0) {
        c_directory_remove (createdPath);
        return 6;
    }

    errno = 0;
    if (c_directory_list (NULL, &count) != NULL || errno != EINVAL) {
        return 1;
    }
    values = c_directory_list (".", &count);
    if (values == NULL || count == 0) {
        c_strv_free (values, count);
        return 2;
    }
    for (index = 0; index < count; ++index) {
        if (values[index] == NULL || values[index][0] == '\0') {
            c_strv_free (values, count);
            return 3;
        }
        if (index != 0 && c_str_compare (values[index - 1], values[index]) > 0) {
            c_strv_free (values, count);
            return 4;
        }
    }
    c_strv_free (values, count);
    errno = 0;
    if (c_directory_list ("clib-no-such-directory", &count) != NULL || errno == 0) {
        return 5;
    }
    return 0;
}
