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

C_END_EXTERN_C

#endif
