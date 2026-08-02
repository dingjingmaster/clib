#include "file.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>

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

int c_file_write_all (const char* path, const void* data, size_t size)
{
    FILE* stream;

    if (path == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return -1;
    }
    stream = fopen (path, "wb");
    if (stream == NULL) {
        return -1;
    }
    if (size != 0 && fwrite (data, 1, size, stream) != size) {
        (void)fclose (stream);
        errno = EIO;
        return -1;
    }
    if (fclose (stream) != 0) {
        return -1;
    }
    return 0;
}

int c_file_size (const char* path, size_t* size)
{
    struct stat status;

    if (path == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (stat (path, &status) != 0) {
        return -1;
    }
    if (!S_ISREG (status.st_mode) || status.st_size < 0 || (uintmax_t)status.st_size > SIZE_MAX) {
        errno = EINVAL;
        return -1;
    }
    *size = (size_t)status.st_size;
    return 0;
}
