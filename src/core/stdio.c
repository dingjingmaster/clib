#include "stdio.h"

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#if !defined(_WIN32)
#include <unistd.h>
#else
#include <direct.h>
#include <io.h>
#endif

#if !defined(_WIN32)
extern FILE* fdopen (int fd, const char* mode);
extern int   lstat (const char* path, struct stat* status);
#endif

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

FILE* c_stdio_fdopen (int fd, const char* mode)
{
    if (fd < 0 || mode == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return fdopen (fd, mode);
}

FILE* c_stdio_freopen (const char* path, const char* mode, FILE* stream)
{
    if (path == NULL || mode == NULL || stream == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return freopen (path, mode, stream);
}

int c_stdio_access (const char* path, int mode)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _access (path, mode);
#else
    return access (path, mode);
#endif
}

int c_stdio_chdir (const char* path)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _chdir (path);
#else
    return chdir (path);
#endif
}

int c_stdio_unlink (const char* path)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _unlink (path);
#else
    return unlink (path);
#endif
}

int c_stdio_rmdir (const char* path)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _rmdir (path);
#else
    return rmdir (path);
#endif
}

int c_stdio_chmod (const char* path, unsigned int mode)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _chmod (path, (int)mode);
#else
    return chmod (path, (mode_t)mode);
#endif
}

int c_stdio_mkdir (const char* path, unsigned int mode)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    (void)mode;
    return _mkdir (path);
#else
    return mkdir (path, (mode_t)mode);
#endif
}

int c_stdio_open (const char* path, int flags, unsigned int mode)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
    return open (path, flags, (mode_t)mode);
}

int c_stdio_creat (const char* path, unsigned int mode)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
    return creat (path, (mode_t)mode);
}

int c_stdio_close (int fd)
{
    if (fd < 0) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _close (fd);
#else
    return close (fd);
#endif
}

int c_stdio_lstat (const char* path, CStdioFileInfo* info)
{
    struct stat status;
    if (path == NULL || info == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return c_stdio_stat (path, info);
#else
    if (lstat (path, &status) != 0)
        return -1;
#endif
    info->size = (int64_t)status.st_size;
    info->modificationTime = (int64_t)status.st_mtime;
    info->regular = S_ISREG (status.st_mode);
    return 0;
}

FILE* c_fopen (const char* path, const char* mode)
{
    return c_stdio_fopen (path, mode);
}

FILE* c_freopen (const char* path, const char* mode, FILE* stream)
{
    return c_stdio_freopen (path, mode, stream);
}

int c_remove (const char* path)
{
    return c_stdio_remove (path);
}

int c_rename (const char* oldPath, const char* newPath)
{
    return c_stdio_rename (oldPath, newPath);
}

int c_stat (const char* path, CStdioFileInfo* info)
{
    return c_stdio_stat (path, info);
}

int c_lstat (const char* path, CStdioFileInfo* info)
{
    return c_stdio_lstat (path, info);
}

int c_access (const char* path, int mode)
{
    return c_stdio_access (path, mode);
}

int c_chdir (const char* path)
{
    return c_stdio_chdir (path);
}

int c_unlink (const char* path)
{
    return c_stdio_unlink (path);
}

int c_rmdir (const char* path)
{
    return c_stdio_rmdir (path);
}

int c_chmod (const char* path, unsigned int mode)
{
    return c_stdio_chmod (path, mode);
}

int c_mkdir (const char* path, unsigned int mode)
{
    return c_stdio_mkdir (path, mode);
}

int c_open (const char* path, int flags, unsigned int mode)
{
    return c_stdio_open (path, flags, mode);
}

int c_creat (const char* path, unsigned int mode)
{
    return c_stdio_creat (path, mode);
}

int c_close (int fd)
{
    return c_stdio_close (fd);
}
