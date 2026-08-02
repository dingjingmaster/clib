#ifndef CLIB_LOG_H
#define CLIB_LOG_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_LOG_LEVEL_ERROR = 1,
    C_LOG_LEVEL_CRITICAL,
    C_LOG_LEVEL_WARNING,
    C_LOG_LEVEL_MESSAGE,
    C_LOG_LEVEL_INFO,
    C_LOG_LEVEL_DEBUG
} CLogLevel;

typedef struct
{
    CStringView name;
    CStringView value;
} CLogField;

typedef void (*CLogFunc) (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields,
                          size_t count, void* userData);

/** @brief 同步发送一次结构化日志事件；不使用全局处理器或系统日志后端。 */
C_API int c_log_emit (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count,
                      CLogFunc callback, void* userData);

C_END_EXTERN_C

#endif
