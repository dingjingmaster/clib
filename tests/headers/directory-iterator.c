#include <clib/directory.h>

int main (void)
{
    CDirectory* directory = c_directory_open (".");
    const char* name = NULL;

    if (directory != NULL) {
        (void)c_directory_next (directory, &name);
        c_directory_free (directory);
    }
    return 0;
}
