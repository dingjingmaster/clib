#include <clib/clib.h>

#include <stdlib.h>
#include <string.h>

int main (void)
{
    void* data = c_malloc (16);

    if (data == NULL) {
        return 1;
    }
    free (data);
    return strcmp (c_version_string (), C_VERSION_STRING) == 0 ? 0 : 2;
}
