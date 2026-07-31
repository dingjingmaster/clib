#include <clib/clib.h>

#include <stdio.h>
#include <stdlib.h>

int main (void)
{
    unsigned char* bytes;
    unsigned char* resized;

    bytes = (unsigned char*)c_calloc (16, sizeof (*bytes));
    if (bytes == NULL) {
        perror ("c_calloc");
        return 1;
    }

    bytes[0] = 42;
    resized = (unsigned char*)c_realloc (bytes, 32);
    if (resized == NULL) {
        c_free (bytes);
        perror ("c_realloc");
        return 1;
    }
    bytes = resized;
    free (bytes);

    bytes = (unsigned char*)malloc (16);
    if (bytes == NULL) {
        perror ("malloc");
        return 1;
    }
    c_free (bytes);

    printf ("clib %s memory example passed\n", c_version_string ());
    return 0;
}
