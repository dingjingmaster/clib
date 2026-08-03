#include <clib/directory.h>
#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdio.h>

int main (void)
{
    char**      values;
    char*       temporaryPath;
    size_t      count;
    size_t      index;
    const char* createdPath = "clib-test-directory";
    const char* nestedPath = "clib-test-directory/a/b";

    c_directory_remove (createdPath);
    if (c_directory_create (createdPath) != 0 || c_directory_remove (createdPath) != 0) {
        c_directory_remove (createdPath);
        return 6;
    }
    if (c_directory_create_parents (nestedPath) != 0 || c_directory_create_parents (nestedPath) != 0 ||
        c_directory_remove (nestedPath) != 0 || c_directory_remove ("clib-test-directory/a") != 0 ||
        c_directory_remove (createdPath) != 0) {
        c_directory_remove (nestedPath);
        c_directory_remove ("clib-test-directory/a");
        c_directory_remove (createdPath);
        return 7;
    }
    if (c_directory_create (createdPath) != 0) {
        return 7;
    }
    {
        FILE* stream = fopen ("clib-test-directory/a-file", "wb");

        if (stream == NULL || fclose (stream) != 0) {
            if (stream != NULL) {
                fclose (stream);
            }
            c_directory_remove (createdPath);
            return 8;
        }
    }
    errno = 0;
    if (c_directory_create_parents ("clib-test-directory/a-file/b") != -1 || errno == 0) {
        remove ("clib-test-directory/a-file");
        c_directory_remove (createdPath);
        return 9;
    }
    remove ("clib-test-directory/a-file");
    if (c_directory_remove (createdPath) != 0) {
        return 10;
    }

    temporaryPath = NULL;
    {
        CDirectory* temporaryDirectory = NULL;

        if (c_directory_create_temp (&temporaryPath) == 0 && temporaryPath != NULL) {
            temporaryDirectory = c_directory_open (temporaryPath);
        }
        if (temporaryDirectory != NULL) {
            c_directory_free (temporaryDirectory);
        }
    }
    if (temporaryPath == NULL || c_directory_remove (temporaryPath) != 0) {
        if (temporaryPath != NULL) {
            c_directory_remove (temporaryPath);
            c_free (temporaryPath);
        }
        return 11;
    }
    c_free (temporaryPath);
    temporaryPath = (char*)"unchanged";
    errno = 0;
    if (c_directory_create_temp (NULL) != -1 || errno != EINVAL) {
        return 12;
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
