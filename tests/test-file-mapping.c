#include <clib/file-mapping.h>

#include <errno.h>
#include <stdio.h>
#include <string.h>

int main (void)
{
    const char    path[] = "clib-test-map.bin";
    const char    expected[] = "mapped";
    CFileMapping* mapping;
    const void*   data;
    FILE*         stream = fopen (path, "wb");

    if (stream == NULL || fwrite (expected, 1, sizeof (expected) - 1, stream) != sizeof (expected) - 1 ||
        fclose (stream) != 0) {
        if (stream != NULL) {
            fclose (stream);
        }
        remove (path);
        return 1;
    }
    mapping = c_file_mapping_open (path);
    remove (path);
    if (mapping == NULL || c_file_mapping_size (mapping) != sizeof (expected) - 1) {
        c_file_mapping_free (mapping);
        return 2;
    }
    if (c_file_mapping_ref (mapping) != mapping)
        return 3;
    data = c_file_mapping_data (mapping);
    if (data == NULL || memcmp (data, expected, sizeof (expected) - 1) != 0) {
        c_file_mapping_free (mapping);
        return 3;
    }
    c_file_mapping_free (mapping);
    c_file_mapping_unref (mapping);
    errno = 0;
    if (c_file_mapping_open (NULL) != NULL || errno != EINVAL) {
        return 5;
    }
    errno = 0;
    if (c_file_mapping_open ("clib-no-such-map.bin") != NULL || errno == 0) {
        return 6;
    }
    stream = fopen (path, "wb");
    if (stream == NULL || fclose (stream) != 0) {
        if (stream != NULL) {
            fclose (stream);
        }
        remove (path);
        return 7;
    }
    mapping = c_file_mapping_open (path);
    remove (path);
    if (mapping == NULL || c_file_mapping_data (mapping) != NULL || c_file_mapping_size (mapping) != 0) {
        c_file_mapping_free (mapping);
        return 8;
    }
    c_file_mapping_free (mapping);
    if (c_file_mapping_data (NULL) != NULL || c_file_mapping_size (NULL) != 0) {
        return 4;
    }
    return 0;
}
