#include "stdio.h"

#include <errno.h>
#include <sys/stat.h>

FILE* c_stdio_fopen (const char* path, const char* mode)
{
    if (path == NULL || mode == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return fopen (path, mode);
}

int c_stdio_remove (const char* path)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
    return remove (path);
}

int c_stdio_rename (const char* oldPath, const char* newPath)
{
    if (oldPath == NULL || newPath == NULL) {
        errno = EINVAL;
        return -1;
    }
    return rename (oldPath, newPath);
}

int c_stdio_stat (const char* path, CStdioFileInfo* info)
{
    struct stat status;
    if (path == NULL || info == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (stat (path, &status) != 0)
        return -1;
    info->size = (int64_t)status.st_size;
    info->modificationTime = (int64_t)status.st_mtime;
    info->regular = S_ISREG (status.st_mode);
    return 0;
}
