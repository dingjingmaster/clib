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
    char*       firstCopy;
    size_t      count = 0;
    int         result;

    errno = 0;
    if (c_directory_open (NULL) != NULL || errno != EINVAL) {
        return 1;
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
    c_directory_free (directory);
    if (result != 0 || count == 0) {
        return 7;
    }
    errno = 0;
    if (c_directory_next (NULL, &name) != -1 || errno != EINVAL) {
        return 8;
    }
    return 0;
}
