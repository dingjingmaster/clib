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
    C_OPTION_ARG_INT64,
    C_OPTION_ARG_BOOLEAN,
    C_OPTION_ARG_DOUBLE,
    C_OPTION_ARG_INT32,
    C_OPTION_ARG_STRING_ARRAY,
    C_OPTION_ARG_UINT64,
    C_OPTION_ARG_UINT32
} COptionArg;

typedef struct _COptionContext COptionContext;
typedef bool (*COptionContextCallback) (int* argc, char*** argv, void* userData);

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

C_API COptionContext* c_option_context_new (const char* summary);
C_API int             c_option_context_add_entries (COptionContext* context, const COptionEntry* entries, size_t count);
C_API int         c_option_context_add_group (COptionContext* context, const char* title, const COptionEntry* entries,
                                              size_t count);
C_API const char* c_option_context_get_summary (const COptionContext* context);
/** 生成上下文帮助文本；结果使用 c_free() 释放。 */
C_API int  c_option_context_get_help (const COptionContext* context, char** help);
C_API int  c_option_context_set_callback (COptionContext* context, COptionContextCallback callback, void* userData);
C_API int  c_option_context_parse (COptionContext* context, int* argc, char*** argv, bool ignoreUnknown);
C_API void c_option_context_free (COptionContext* context);

C_END_EXTERN_C

#endif
