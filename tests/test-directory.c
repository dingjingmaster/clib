#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include <clib/directory.h>
#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <sys/stat.h>
#endif
#if !defined(_WIN32)
#include <unistd.h>
#endif

int main (void)
{
    char**      values;
    char*       temporaryPath;
    size_t      count;
    size_t      index;
    const char* createdPath = "clib-test-directory";
    const char* nestedPath = "clib-test-directory/a/b";

    c_directory_remove (createdPath);
    if (c_directory_create_with_mode (createdPath, 0750U) != 0) {
        c_directory_remove (createdPath);
        return 26;
    }
#if !defined(_WIN32)
    {
        struct stat status;
        if (stat (createdPath, &status) != 0 || (status.st_mode & 07777U) != 0750U) {
            c_directory_remove (createdPath);
            return 27;
        }
    }
#endif
    if (c_directory_remove (createdPath) != 0) {
        return 28;
    }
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
    if (c_directory_create_parents_with_mode (nestedPath, 0750U) != 0) {
        c_directory_remove (nestedPath);
        c_directory_remove ("clib-test-directory/a");
        c_directory_remove (createdPath);
        return 30;
    }
    if (c_directory_remove (nestedPath) != 0 || c_directory_remove ("clib-test-directory/a") != 0) {
        c_directory_remove (nestedPath);
        c_directory_remove ("clib-test-directory/a");
        c_directory_remove (createdPath);
        return 31;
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
    if (c_directory_open ("clib-test-directory/a-file") != NULL || errno == 0) {
        remove ("clib-test-directory/a-file");
        c_directory_remove (createdPath);
        return 41;
    }
    errno = 0;
    {
        FILE* preserved = fopen ("clib-test-directory/a-file", "rb");

        if (c_directory_remove ("clib-test-directory/a-file") != -1 || errno == 0 || preserved == NULL) {
            if (preserved != NULL) {
                fclose (preserved);
            }
            remove ("clib-test-directory/a-file");
            c_directory_remove (createdPath);
            return 42;
        }
        fclose (preserved);
    }
    errno = 0;
    if (c_directory_remove_recursive ("clib-test-directory/a-file") != -1 || errno == 0) {
        remove ("clib-test-directory/a-file");
        c_directory_remove (createdPath);
        return 43;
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

    if (c_directory_create_temp (&temporaryPath) != 0 || temporaryPath == NULL)
        return 13;
    {
        char* nested = (char*)malloc (strlen (temporaryPath) + 8);
        FILE* stream;
        if (nested == NULL)
            return 14;
        sprintf (nested, "%s/nested", temporaryPath);
        if (c_directory_create_parents (nested) != 0) {
            free (nested);
            c_free (temporaryPath);
            return 15;
        }
        {
            char* filePath = (char*)malloc (strlen (nested) + 8);
            if (filePath == NULL)
                return 16;
            sprintf (filePath, "%s/file", nested);
            stream = fopen (filePath, "wb");
            free (filePath);
        }
        if (stream == NULL || fclose (stream) != 0) {
            free (nested);
            c_free (temporaryPath);
            return 16;
        }
        if (c_directory_remove_recursive (temporaryPath) != 0) {
            free (nested);
            c_free (temporaryPath);
            return 17;
        }
        free (nested);
    }
    c_free (temporaryPath);
    errno = 0;
    if (c_directory_remove_recursive ("/") != -1 || errno != EINVAL)
        return 18;
    errno = 0;
    if (c_directory_remove_recursive (".") != -1 || errno != EINVAL)
        return 19;
    errno = 0;
    if (c_directory_remove_recursive ("a/../b") != -1 || errno != EINVAL)
        return 20;
#if !defined(_WIN32)
    if (c_directory_create_temp (&temporaryPath) != 0 || temporaryPath == NULL)
        return 21;
    {
        char* root = (char*)malloc (strlen (temporaryPath) + 8);
        char* child;
        char* outside;
        char* linkPath;
        FILE* outsideFile;
        if (root == NULL)
            return 22;
        sprintf (root, "%s/root", temporaryPath);
        child = (char*)malloc (strlen (root) + 8);
        outside = (char*)malloc (strlen (temporaryPath) + 9);
        linkPath = (char*)malloc (strlen (root) + 16);
        if (child == NULL || outside == NULL || linkPath == NULL)
            return 23;
        sprintf (child, "%s/child", root);
        sprintf (outside, "%s/outside", temporaryPath);
        sprintf (linkPath, "%s/link", child);
        outsideFile = fopen (outside, "wb");
        if (outsideFile != NULL)
            fclose (outsideFile);
        if (c_directory_create_parents (child) != 0 || outsideFile == NULL || symlink (outside, linkPath) != 0 ||
            c_directory_remove_recursive (root) != 0 || access (outside, F_OK) != 0) {
            free (root);
            free (child);
            free (outside);
            free (linkPath);
            c_directory_remove_recursive (temporaryPath);
            c_free (temporaryPath);
            return 24;
        }
        remove (outside);
        free (root);
        free (child);
        free (outside);
        free (linkPath);
    }
    if (c_directory_remove_recursive (temporaryPath) != 0)
        return 25;
    c_free (temporaryPath);
#endif
    temporaryPath = (char*)"unchanged";
    errno = 0;
    if (c_directory_create_temp (NULL) != -1 || errno != EINVAL) {
        return 12;
    }
    errno = 0;
    if (c_directory_create (NULL) != -1 || errno != EINVAL) {
        return 44;
    }
    errno = 0;
    if (c_directory_create_parents (NULL) != -1 || errno != EINVAL) {
        return 45;
    }
    errno = 0;
    if (c_directory_remove (NULL) != -1 || errno != EINVAL) {
        return 46;
    }

    count = 23;
    errno = 0;
    if (c_directory_list (NULL, &count) != NULL || errno != EINVAL || count != 23) {
        return 1;
    }
    count = 23;
    errno = 0;
    if (c_directory_list ("clib-no-such-directory", &count) != NULL || errno == 0 || count != 23) {
        return 6;
    }
    errno = 0;
    if (c_directory_list (".", NULL) != NULL || errno != EINVAL) {
        return 33;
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
    return 0;
}
