#ifndef CLIB_LOG_H
#define CLIB_LOG_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

C_BEGIN_EXTERN_C

#ifndef C_LOG_DOMAIN
#define C_LOG_DOMAIN "CLIB"
#endif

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

typedef void (*CLogFunc) (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count, void* userData);
typedef CLogFunc CLogWriter;

typedef uint32_t CLogLevelMask;

enum
{
    C_LOG_MASK_ERROR = UINT32_C (1) << 0,
    C_LOG_MASK_CRITICAL = UINT32_C (1) << 1,
    C_LOG_MASK_WARNING = UINT32_C (1) << 2,
    C_LOG_MASK_MESSAGE = UINT32_C (1) << 3,
    C_LOG_MASK_INFO = UINT32_C (1) << 4,
    C_LOG_MASK_DEBUG = UINT32_C (1) << 5,
    C_LOG_MASK_ALL = UINT32_C (0x3f)
};

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CLogRouter CLogRouter;
typedef struct _CLogFileWriter CLogFileWriter;
/* NOLINTEND(bugprone-reserved-identifier) */

/** @brief 同步发送一次结构化日志事件；不使用全局处理器或系统日志后端。 */
C_API int c_log_emit            (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count, CLogFunc callback, void* userData);
C_API int c_log                 (CStringView domain, CLogLevel level, CStringView message);
C_API int c_log_structured      (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count);
C_API int c_log_set_handler     (CStringView domain, CLogLevelMask levels, CLogFunc callback, void* userData, uint64_t* handlerId);
C_API int c_log_remove_handler  (uint64_t handlerId);
C_API int c_log_set_always_fatal (CLogLevelMask mask);
C_API int c_log_get_always_fatal (CLogLevelMask* mask);
C_API int c_log_set_min_level   (CLogLevel level);
C_API int c_log_get_min_level   (CLogLevel* level);
C_API int c_log_set_writer      (CLogWriter writer, void* userData);
C_API const char* c_log_level_to_string     (CLogLevel level);
C_API int         c_log_set_debug_enabled   (bool enabled);
C_API bool        c_log_get_debug_enabled   (void);
C_API int         c_log_set_debug_domains   (const char* domains);
C_API bool        c_log_debug_enabled       (CStringView domain);
C_API int         c_log_debug               (CStringView domain, CStringView message);

/** @brief 创建显式日志路由器；路由器不使用全局状态。 */
C_API CLogRouter*   c_log_router_new    (void);

/** @brief 释放路由器及其内部 handler；不得在 handler 回调期间调用。 */
C_API void          c_log_router_free   (CLogRouter* router);

/**
 * @brief 注册同步日志 handler。
 * @param domain: 精确匹配 domain；使用空 CStringView 表示默认 handler。
 * @param levels: 需要接收的 CLogLevelMask。
 * @param callback: handler 回调，不可为 NULL。
 * @param handlerId: 接收路由器拥有的 handler ID，不可为 NULL。
 * @note domain 文本由路由器复制；回调参数只在回调期间借用。
 */
C_API int c_log_router_add (CLogRouter* router, CStringView domain, CLogLevelMask levels, CLogFunc callback, void* userData, uint64_t* handlerId);

/** @brief 移除 handler；重复移除返回 ENOENT。 */
C_API int c_log_router_remove (CLogRouter* router, uint64_t handlerId);

/** @brief 设置路由器 fatal mask；仅保存配置，不终止进程。 */
C_API int c_log_router_set_fatal_mask (CLogRouter* router, CLogLevelMask mask);

/** @brief 获取路由器 fatal mask。 */
C_API int c_log_router_get_fatal_mask   (const CLogRouter* router, CLogLevelMask* mask);
C_API int c_log_router_set_min_level    (CLogRouter* router, CLogLevel level);
C_API int c_log_router_get_min_level    (const CLogRouter* router, CLogLevel* level);

/**
 * @brief 按注册顺序同步分发日志事件。
 * @note handler 注册/移除不得与本调用并发；多个线程可在不修改路由器时并发调用。
 */
C_API int c_log_router_emit (const CLogRouter* router, CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count);
C_API int c_log_router_set_writer (CLogRouter* router, CLogWriter writer, void* userData);
/** @brief 将结构化事件写为单行 JSON；userData 为 FILE*，NULL 时使用 stderr。 */
C_API void c_log_write_json (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count, void* userData);
C_API void c_log_write_text (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count, void* userData);
C_API void c_log_writer_default (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count, void* userData);
C_API CLogFileWriter* c_log_file_writer_new (const char* path, uint64_t maxSize);
C_API void            c_log_file_writer_free (CLogFileWriter* writer);
C_API void            c_log_file_writer_write (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count, void* userData);

/**
 * @brief 格式化写日志
 * @param level 输出日志级别
 * @param file 日志所在文件
 * @param function 日志所在函数
 * @param line 日志所在行数
 * @param format
 * @param ...
 */
C_API void c_log_write_format (CLogLevel level, const char* file, const char* function, int line, const char* format, ...);

#define C_LOG_DEBUG(...)     do { c_log_write_format(C_LOG_LEVEL_DEBUG, __FILE__, __func__, __LINE__, __VA_ARGS__); } while (0)
#define C_LOG_INFO(...)      do { c_log_write_format(C_LOG_LEVEL_INFO, __FILE__, __func__, __LINE__, __VA_ARGS__); } while (0)
#define C_LOG_WARNING(...)   do { c_log_write_format(C_LOG_LEVEL_WARNING, __FILE__, __func__, __LINE__, __VA_ARGS__); } while (0)
#define C_LOG_ERROR(...)     do { c_log_write_format(C_LOG_LEVEL_ERROR, __FILE__, __func__, __LINE__, __VA_ARGS__); } while (0)

C_END_EXTERN_C

#endif
