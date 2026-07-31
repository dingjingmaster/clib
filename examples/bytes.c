#include <clib/clib.h>

#include <stdio.h>
#include <stdlib.h>

int main (void)
{
    static const unsigned char source[] = {1, 2, 3, 4, 5};
    CBytes*                    bytes = NULL;
    CBytes*                    slice = NULL;
    void*                      data = NULL;
    size_t                     size = 0;

    bytes = c_bytes_new (source, sizeof (source));
    if (bytes == NULL) {
        return 1;
    }

    slice = c_bytes_slice (bytes, 1, 3);
    c_bytes_unref (bytes);
    if (slice == NULL) {
        return 1;
    }
    if (c_bytes_unref_to_data (slice, &data, &size) != 0) {
        c_bytes_unref (slice);
        return 1;
    }

    printf ("slice size: %zu\n", size);
    free (data);
    return size == 3 ? 0 : 1;
}
