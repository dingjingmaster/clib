#ifndef CLIB_STDIO_H
#define CLIB_STDIO_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

C_BEGIN_EXTERN_C

typedef struct
{
    int64_t size;
    int64_t modificationTime;
    bool    regular;
} CStdioFileInfo;

C_API FILE* c_stdio_fopen (const char* path, const char* mode);
C_API int   c_stdio_remove (const char* path);
C_API int   c_stdio_rename (const char* oldPath, const char* newPath);
C_API int   c_stdio_stat (const char* path, CStdioFileInfo* info);
C_API FILE* c_stdio_fdopen (int fd, const char* mode);
C_API FILE* c_stdio_freopen (const char* path, const char* mode, FILE* stream);
C_API int   c_stdio_access (const char* path, int mode);
C_API int   c_stdio_chdir (const char* path);
C_API int   c_stdio_unlink (const char* path);
C_API int   c_stdio_rmdir (const char* path);
C_API int   c_stdio_chmod (const char* path, unsigned int mode);
C_API int   c_stdio_mkdir (const char* path, unsigned int mode);
C_API int   c_stdio_open (const char* path, int flags, unsigned int mode);
C_API int   c_stdio_creat (const char* path, unsigned int mode);
C_API int   c_stdio_close (int fd);
C_API int   c_stdio_lstat (const char* path, CStdioFileInfo* info);

C_API FILE* c_fopen (const char* path, const char* mode);
C_API FILE* c_freopen (const char* path, const char* mode, FILE* stream);
C_API int   c_remove (const char* path);
C_API int   c_rename (const char* oldPath, const char* newPath);
C_API int   c_stat (const char* path, CStdioFileInfo* info);
C_API int   c_lstat (const char* path, CStdioFileInfo* info);
C_API int   c_access (const char* path, int mode);
C_API int   c_chdir (const char* path);
C_API int   c_unlink (const char* path);
C_API int   c_rmdir (const char* path);
C_API int   c_chmod (const char* path, unsigned int mode);
C_API int   c_mkdir (const char* path, unsigned int mode);
C_API int   c_open (const char* path, int flags, unsigned int mode);
C_API int   c_creat (const char* path, unsigned int mode);
C_API int   c_close (int fd);

C_END_EXTERN_C

#endif
