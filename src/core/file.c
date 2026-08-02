#include "file.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdio.h>

int c_file_read_all (const char* path, void** data, size_t* size)
{
    FILE*  stream;
    long   length;
    void*  buffer;
    size_t readSize;

    if (path == NULL || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    stream = fopen (path, "rb");
    if (stream == NULL) {
        return -1;
    }
    if (fseek (stream, 0, SEEK_END) != 0) {
        fclose (stream);
        return -1;
    }
    length = ftell (stream);
    if (length < 0 || fseek (stream, 0, SEEK_SET) != 0) {
        fclose (stream);
        errno = EIO;
        return -1;
    }
    buffer = c_malloc ((size_t)length == 0 ? 1 : (size_t)length);
    if (buffer == NULL) {
        fclose (stream);
        return -1;
    }
    readSize = fread (buffer, 1, (size_t)length, stream);
    if (readSize != (size_t)length || ferror (stream) != 0) {
        c_free (buffer);
        fclose (stream);
        errno = EIO;
        return -1;
    }
    if (fclose (stream) != 0) {
        c_free (buffer);
        return -1;
    }
    *data = buffer;
    *size = (size_t)length;
    return 0;
}
