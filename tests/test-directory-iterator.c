#include <clib/directory.h>
#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdio.h>
#include <string.h>

int main (void)
{
    CDirectory* directory;
    const char* name;
    const char* firstName;
    const char* preservedName = "preserved";
    char*       firstCopy;
    size_t      count = 0;
    int         result;

    errno = 0;
    if (c_directory_open (NULL) != NULL || errno != EINVAL) {
        return 1;
    }
    errno = 0;
    if (c_directory_open ("") != NULL || errno != EINVAL) {
        return 9;
    }
    errno = 0;
    if (c_directory_open ("clib-no-such-directory") != NULL || errno == 0) {
        return 10;
    }
    directory = c_directory_open (".");
    if (directory == NULL) {
        return 2;
    }
    result = c_directory_next (directory, &firstName);
    if (result != 1 || firstName == NULL) {
        c_directory_free (directory);
        return 3;
    }
    firstCopy = c_strdup (firstName);
    if (firstCopy == NULL) {
        c_directory_free (directory);
        return 4;
    }
    if (c_directory_rewind (directory) != 0 || c_directory_next (directory, &name) != 1 ||
        strcmp (firstCopy, name) != 0) {
        c_free (firstCopy);
        c_directory_free (directory);
        return 5;
    }
    c_free (firstCopy);
    count = 1;
    while ((result = c_directory_next (directory, &name)) == 1) {
        if (name == NULL || name[0] == '\0' || strcmp (name, ".") == 0 || strcmp (name, "..") == 0) {
            c_directory_free (directory);
            return 6;
        }
        ++count;
    }
    if (result != 0 || count == 0) {
        c_directory_free (directory);
        return 7;
    }
    name = preservedName;
    errno = 0;
    if (c_directory_next (directory, &name) != 0 || name != preservedName) {
        c_directory_free (directory);
        return 11;
    }
    if (c_directory_rewind (directory) != 0 || c_directory_next (directory, &name) != 1 || name == NULL) {
        c_directory_free (directory);
        return 14;
    }
    errno = 0;
    if (c_directory_next (NULL, &name) != -1 || errno != EINVAL) {
        c_directory_free (directory);
        return 8;
    }
    errno = 0;
    if (c_directory_next (directory, NULL) != -1 || errno != EINVAL) {
        c_directory_free (directory);
        return 12;
    }
    errno = 0;
    if (c_directory_rewind (NULL) != -1 || errno != EINVAL) {
        c_directory_free (directory);
        return 13;
    }
    c_directory_free (directory);
    return 0;
}
