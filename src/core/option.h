#ifndef CLIB_OPTION_H
#define CLIB_OPTION_H

#include <clib/macro.h>
#include <clib/quark.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_OPTION_FLAG_NONE = 0,
    C_OPTION_FLAG_HIDDEN = 1 << 0,
    C_OPTION_FLAG_IN_MAIN = 1 << 1,
    C_OPTION_FLAG_REVERSE = 1 << 2,
    C_OPTION_FLAG_NO_ARG = 1 << 3,
    C_OPTION_FLAG_FILENAME = 1 << 4,
    C_OPTION_FLAG_OPTIONAL_ARG = 1 << 5,
    C_OPTION_FLAG_NOALIAS = 1 << 6,
    C_OPTION_FLAG_DEPRECATED = 1 << 7
} COptionFlags;

#define C_OPTION_REMAINING ""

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
    C_OPTION_ARG_UINT32,
    C_OPTION_ARG_FILENAME,
    C_OPTION_ARG_FILENAME_ARRAY,
    C_OPTION_ARG_CALLBACK
} COptionArg;

typedef struct _COptionContext COptionContext;
typedef struct _COptionGroup   COptionGroup;
typedef bool (*COptionArgFunc) (const char* optionName, const char* value, void* userData);
typedef bool (*COptionContextCallback) (int* argc, char*** argv, void* userData);
typedef bool (*COptionGroupCallback) (COptionGroup* group, void* userData);
typedef const char* (*COptionTranslateFunc) (const char* text, void* userData);

typedef struct
{
    const char* longName;
    char        shortName;
    COptionArg  arg;
    void*       target;
    int         flags;
    const char* description;
    const char* argDescription;
} COptionEntry;

/**
 * @brief 解析命令行选项并原地压缩剩余参数。
 * @note 支持 `--long`, `--long=value`, `-x`, 短选项组合和 `--`；不访问环境或系统 Shell。
 */
C_API int    c_option_parse (int* argc, char*** argv, const COptionEntry* entries, size_t count, bool ignoreUnknown);
C_API int    c_option_parse_with_data (int* argc, char*** argv, const COptionEntry* entries, size_t count,
                                       bool ignoreUnknown, void* userData);
C_API CQuark c_option_error_quark (void);

C_API COptionContext* c_option_context_new (const char* summary);
C_API int             c_option_context_add_entries (COptionContext* context, const COptionEntry* entries, size_t count);
C_API int c_option_context_add_group (COptionContext* context, const char* title, const COptionEntry* entries,
                                      size_t count);
C_API int c_option_context_add_option_group (COptionContext* context, COptionGroup* group);
C_API int c_option_context_set_main_group (COptionContext* context, COptionGroup* group);
C_API const COptionGroup* c_option_context_get_main_group (const COptionContext* context);
C_API const char*         c_option_context_get_summary (const COptionContext* context);
C_API int                 c_option_context_set_summary (COptionContext* context, const char* summary);
C_API int                 c_option_context_set_description (COptionContext* context, const char* description);
C_API const char*         c_option_context_get_description (const COptionContext* context);
C_API int                 c_option_context_set_help_enabled (COptionContext* context, bool helpEnabled);
C_API bool                c_option_context_get_help_enabled (const COptionContext* context);
C_API int                 c_option_context_set_ignore_unknown_options (COptionContext* context, bool ignoreUnknown);
C_API bool                c_option_context_get_ignore_unknown_options (const COptionContext* context);
C_API int                 c_option_context_set_strict_posix (COptionContext* context, bool strictPosix);
C_API bool                c_option_context_get_strict_posix (const COptionContext* context);
C_API int c_option_context_set_translate_func (COptionContext* context, COptionTranslateFunc translate, void* userData);
/** 生成上下文帮助文本；结果使用 c_free() 释放。 */
C_API int  c_option_context_get_help (const COptionContext* context, char** help);
C_API int  c_option_context_set_callback (COptionContext* context, COptionContextCallback callback, void* userData);
C_API int  c_option_context_parse (COptionContext* context, int* argc, char*** argv, bool ignoreUnknown);
C_API int  c_option_context_parse_strv (COptionContext* context, char*** argv);
C_API void c_option_context_free (COptionContext* context);

C_API COptionGroup* c_option_group_new (const char* title);
C_API int           c_option_group_add_entries (COptionGroup* group, const COptionEntry* entries, size_t count);
C_API int           c_option_group_set_parse_hooks (COptionGroup* group, COptionGroupCallback preParse,
                                                    COptionGroupCallback postParse, void* userData);
C_API const char*   c_option_group_get_title (const COptionGroup* group);
C_API void          c_option_group_free (COptionGroup* group);

C_END_EXTERN_C

#endif
