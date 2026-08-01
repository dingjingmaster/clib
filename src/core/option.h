#ifndef CLIB_OPTION_H
#define CLIB_OPTION_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_OPTION_ARG_NONE,
    C_OPTION_ARG_STRING,
    C_OPTION_ARG_INT64
} COptionArg;

typedef struct
{
    const char* longName;
    char        shortName;
    COptionArg  arg;
    void*       target;
} COptionEntry;

/**
 * @brief 解析命令行选项并原地压缩剩余参数。
 * @note 支持 `--long`, `--long=value`, `-x`, 短选项组合和 `--`；不访问环境或系统 Shell。
 */
C_API int c_option_parse (int* argc, char*** argv, const COptionEntry* entries, size_t count, bool ignoreUnknown);

C_END_EXTERN_C

#endif
