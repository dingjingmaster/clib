#include "log.h"

#include "memory.h"

#include <clib/path.h>
#include <clib/mutex.h>
#include <clib/stdio.h>
#include <clib/directory.h>
#include <clib/string-util.h>

#include "time.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

static CLogRouter* gsLogRouter;
static bool        gsLogDebugEnabled;
static char*       gsLogDebugDomains;

const char* c_log_level_to_string (CLogLevel level)
{
    switch (level) {
    case C_LOG_LEVEL_ERROR:
        return "ERROR  ";
    case C_LOG_LEVEL_CRITICAL:
        return "CRIT   ";
    case C_LOG_LEVEL_WARNING:
        return "WARN   ";
    case C_LOG_LEVEL_MESSAGE:
        return "MSG    ";
    case C_LOG_LEVEL_INFO:
        return "INFO   ";
    case C_LOG_LEVEL_DEBUG:
        return "DEBUG  ";
    default:
        return "UNKNOWN";
    }
}

static void c_log_json_string (FILE* stream, CStringView value)
{
    size_t index;

    fputc ('"', stream);
    for (index = 0; index < value.size; ++index) {
        unsigned char character = (unsigned char)value.data[index];
        if (character == '"' || character == '\\') {
            fputc ('\\', stream);
            fputc ((int)character, stream);
        } else if (character == '\n') {
            fputs ("\\n", stream);
        } else if (character == '\r') {
            fputs ("\\r", stream);
        } else if (character == '\t') {
            fputs ("\\t", stream);
        } else if (character < 0x20) {
            fprintf (stream, "\\u%04x", (unsigned int)character);
        } else {
            fputc ((int)character, stream);
        }
    }
    fputc ('"', stream);
}

void c_log_write_json (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields,
                       size_t count, void* userData)
{
    FILE* stream = userData == NULL ? stderr : (FILE*)userData;
    size_t index;

    fputs ("{\"domain\":", stream);
    c_log_json_string (stream, domain);
    fprintf (stream, ",\"level\":%d,\"message\":", (int)level);
    c_log_json_string (stream, message);
    fputs (",\"fields\":{", stream);
    for (index = 0; index < count; ++index) {
        if (index != 0)
            fputc (',', stream);
        c_log_json_string (stream, fields[index].name);
        fputc (':', stream);
        c_log_json_string (stream, fields[index].value);
    }
    fputs ("}}\n", stream);
    (void)fflush (stream);
}

void c_log_write_text (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count,
                       void* userData)
{
    FILE*  stream = userData == NULL ? stderr : (FILE*)userData;
    size_t index;

    fprintf (stream, "%.*s %s: %.*s", (int)domain.size, domain.data != NULL ? domain.data : "",
             c_log_level_to_string (level), (int)message.size, message.data != NULL ? message.data : "");
    for (index = 0; index < count; ++index) {
        fprintf (stream, " %.*s=%.*s", (int)fields[index].name.size, fields[index].name.data,
                 (int)fields[index].value.size, fields[index].value.data != NULL ? fields[index].value.data : "");
    }
    fputc ('\n', stream);
    (void)fflush (stream);
}

void c_log_writer_default (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields,
                           size_t count, void* userData)
{
    c_log_write_text (domain, level, message, fields, count, userData);
}

struct _CLogFileWriter
{
    CMutex   lock;
    FILE*    stream;
    char*    path;
    uint64_t maxSize;
};

static int c_log_file_writer_prepare_parent_dir (const char* path)
{
    char* dir;
    int   result = 0;

    dir = c_path_dirname (path);
    if (dir == NULL)
        return -1;
    if (strcmp (dir, ".") != 0 && strcmp (dir, "/") != 0)
        result = c_directory_create_parents_with_mode (dir, 0755U);
    c_free (dir);
    return result;
}

static bool c_log_file_writer_exceeds_limit_locked (CLogFileWriter* writer)
{
    CStdioFileInfo info;

    if (writer->maxSize == 0 || writer->path == NULL || writer->stream == NULL)
        return false;
    (void)fflush (writer->stream);
    if (c_stdio_stat (writer->path, &info) != 0 || !info.regular)
        return false;
    return info.size > (int64_t)writer->maxSize;
}

static bool c_log_file_writer_truncate_locked (CLogFileWriter* writer)
{
    FILE* stream;

    if (writer == NULL || writer->path == NULL)
        return false;
    stream = c_fopen (writer->path, "w");
    if (stream == NULL)
        return false;
    if (writer->stream != NULL)
        (void)fclose (writer->stream);
    writer->stream = stream;
    return true;
}

CLogFileWriter* c_log_file_writer_new (const char* path, uint64_t maxSize)
{
    CLogFileWriter* writer;
    FILE*           stream;
    char*           pathCopy;

    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return NULL;
    }
    if (c_log_file_writer_prepare_parent_dir (path) != 0)
        return NULL;
    stream = c_fopen (path, "a");
    if (stream == NULL)
        return NULL;
    pathCopy = c_strdup (path);
    if (pathCopy == NULL) {
        (void)fclose (stream);
        return NULL;
    }
    writer = c_calloc (1, sizeof (*writer));
    if (writer == NULL) {
        c_free (pathCopy);
        (void)fclose (stream);
        return NULL;
    }
    if (!c_mutex_init (&writer->lock)) {
        c_free (writer);
        c_free (pathCopy);
        (void)fclose (stream);
        return NULL;
    }
    writer->stream = stream;
    writer->path = pathCopy;
    writer->maxSize = maxSize;
    return writer;
}

void c_log_file_writer_free (CLogFileWriter* writer)
{
    if (writer == NULL)
        return;
    c_mutex_lock (&writer->lock);
    if (writer->stream != NULL) {
        (void)fflush (writer->stream);
        (void)fclose (writer->stream);
        writer->stream = NULL;
    }
    c_free (writer->path);
    writer->path = NULL;
    c_mutex_unlock (&writer->lock);
    c_mutex_clear (&writer->lock);
    c_free (writer);
}

void c_log_file_writer_write (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields,
                              size_t count, void* userData)
{
    CLogFileWriter* writer = (CLogFileWriter*)userData;

    if (writer == NULL)
        return;
    c_mutex_lock (&writer->lock);
    if (writer->stream != NULL) {
        if (c_log_file_writer_exceeds_limit_locked (writer))
            (void)c_log_file_writer_truncate_locked (writer);
        c_log_write_text (domain, level, message, fields, count, writer->stream);
        if (c_log_file_writer_exceeds_limit_locked (writer) && c_log_file_writer_truncate_locked (writer))
            c_log_write_text (domain, level, message, fields, count, writer->stream);
    }
    c_mutex_unlock (&writer->lock);
}

static inline const char* log_file_name(const char* file)
{
    const char* slash = NULL;
    const char* backslash = NULL;
    const char* separator = NULL;

    if (NULL == file) {
        return "";
    }

    slash = strrchr(file, '/');
    backslash = strrchr(file, '\\');
    if (NULL == slash) {
        separator = backslash;
    }
    else if (NULL == backslash) {
        separator = slash;
    }
    else {
        separator = slash > backslash ? slash : backslash;
    }

    return NULL != separator ? separator + 1 : file;
}

void c_log_write_format(CLogLevel level, const char* file, const char* function, int line, const char* format, ...)
{
    int       finalSize = 0;
    int       messageSize = 0;
    char      timeBuffer[32];
    char      messageBuffer[1024];
    char      finalStackBuffer[1400];
    char*     message = messageBuffer;
    char*     finalMessage = finalStackBuffer;
    time_t    now;
    struct tm localTime;
    va_list   args;
    const char* fileName = log_file_name(file);

    if (NULL == format) {
        return;
    }

    now = time(NULL);
    if ((time_t) -1 == now || NULL == c_localtime_r(&now, &localTime)
            || 0U == strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M:%S", &localTime)) {
        (void) snprintf(timeBuffer, sizeof(timeBuffer), "0000-00-00 00:00:00");
    }

    va_start(args, format);
    messageSize = vsnprintf(messageBuffer, sizeof(messageBuffer), format, args);
    va_end(args);
    if (messageSize < 0) {
        return;
    }

    if ((size_t) messageSize >= sizeof(messageBuffer)) {
        va_list retryArgs;

        message = (char*) c_malloc0((size_t) messageSize + 1U);
        if (NULL == message) {
            return;
        }

        va_start(retryArgs, format);
        (void) vsnprintf(message, (size_t) messageSize + 1U, format, retryArgs);
        va_end(retryArgs);
    }

    finalSize = snprintf(finalStackBuffer, sizeof(finalStackBuffer), "[%s] %s:%s:%d -- %s",
                         timeBuffer, fileName, NULL != function ? function : "", line, message);
    if (finalSize < 0) {
        if (message != messageBuffer) {
            c_free(message);
        }
        return;
    }

    if ((size_t) finalSize >= sizeof(finalStackBuffer)) {
        finalMessage = (char*) c_malloc0((size_t) finalSize + 1U);
        if (NULL == finalMessage) {
            if (message != messageBuffer) {
                c_free(message);
            }
            return;
        }
        (void) snprintf(finalMessage, (size_t) finalSize + 1U, "[%s] %s:%s:%d -- %s",
                        timeBuffer, fileName, NULL != function ? function : "", line, message);
    }

    if (C_LOG_LEVEL_DEBUG == level) {
        (void) c_log_debug(c_string_view_from_cstr(C_LOG_DOMAIN), c_string_view_from_cstr(finalMessage));
    }
    else {
        (void) c_log(c_string_view_from_cstr(C_LOG_DOMAIN), level, c_string_view_from_cstr(finalMessage));
    }

    if (finalMessage != finalStackBuffer) {
        c_free(finalMessage);
    }
    if (message != messageBuffer) {
        c_free(message);
    }
}

typedef struct
{
    uint64_t      id;
    char*         domain;
    CLogLevelMask levels;
    CLogFunc      callback;
    void*         userData;
} CLogHandler;

struct _CLogRouter
{
    CLogHandler*  handlers;
    size_t        size;
    size_t        capacity;
    uint64_t      nextId;
    CLogLevelMask fatalMask;
    CLogLevel     minLevel;
    CLogWriter    writer;
    void*         writerData;
};

static int c_log_validate (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields,
                           size_t count)
{
    size_t index;

    if ((domain.data == NULL && domain.size != 0) || (message.data == NULL && message.size != 0) ||
        (count != 0 && fields == NULL) || level < C_LOG_LEVEL_ERROR || level > C_LOG_LEVEL_DEBUG) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < count; ++index) {
        if (fields[index].name.size == 0 || fields[index].name.data == NULL ||
            (fields[index].value.data == NULL && fields[index].value.size != 0)) {
            errno = EINVAL;
            return -1;
        }
    }
    return 0;
}

static CLogLevelMask c_log_level_bit (CLogLevel level)
{
    return UINT32_C (1) << (unsigned)(level - C_LOG_LEVEL_ERROR);
}

static bool c_log_level_valid (CLogLevel level)
{
    return level >= C_LOG_LEVEL_ERROR && level <= C_LOG_LEVEL_DEBUG;
}

static bool c_log_domain_equal (const char* domain, CStringView value)
{
    return domain == NULL ||
           (strlen (domain) == value.size && (value.size == 0 || memcmp (domain, value.data, value.size) == 0));
}

static int c_log_router_reserve (CLogRouter* router, size_t capacity)
{
    CLogHandler* handlers;

    if (capacity <= router->capacity)
        return 0;
    handlers = c_realloc_array (router->handlers, capacity, sizeof (*handlers));
    if (handlers == NULL)
        return -1;
    router->handlers = handlers;
    router->capacity = capacity;
    return 0;
}

int c_log_emit (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count,
                CLogFunc callback, void* userData)
{
    if (callback == NULL || c_log_validate (domain, level, message, fields, count) != 0) {
        errno = EINVAL;
        return -1;
    }
    callback (domain, level, message, fields, count, userData);
    return 0;
}

CLogRouter* c_log_router_new (void)
{
    CLogRouter* router = c_calloc (1, sizeof (*router));
    if (router != NULL) {
        router->nextId = 1;
        router->fatalMask = C_LOG_MASK_ERROR;
        router->minLevel = C_LOG_LEVEL_DEBUG;
    }
    return router;
}

static CLogRouter* c_log_global_router (void)
{
    if (gsLogRouter == NULL)
        gsLogRouter = c_log_router_new ();
    return gsLogRouter;
}

int c_log (CStringView domain, CLogLevel level, CStringView message)
{
    return c_log_structured (domain, level, message, NULL, 0);
}

int c_log_structured (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count)
{
    CLogRouter* router = c_log_global_router ();
    if (router == NULL)
        return -1;
    return c_log_router_emit (router, domain, level, message, fields, count);
}

int c_log_set_handler (CStringView domain, CLogLevelMask levels, CLogFunc callback, void* userData, uint64_t* handlerId)
{
    CLogRouter* router = c_log_global_router ();
    if (router == NULL)
        return -1;
    return c_log_router_add (router, domain, levels, callback, userData, handlerId);
}

int c_log_remove_handler (uint64_t handlerId)
{
    CLogRouter* router = c_log_global_router ();
    if (router == NULL)
        return -1;
    return c_log_router_remove (router, handlerId);
}

int c_log_set_always_fatal (CLogLevelMask mask)
{
    CLogRouter* router = c_log_global_router ();
    if (router == NULL)
        return -1;
    return c_log_router_set_fatal_mask (router, mask);
}

int c_log_get_always_fatal (CLogLevelMask* mask)
{
    CLogRouter* router = c_log_global_router ();
    if (router == NULL)
        return -1;
    return c_log_router_get_fatal_mask (router, mask);
}

int c_log_set_min_level (CLogLevel level)
{
    CLogRouter* router = c_log_global_router ();
    if (router == NULL)
        return -1;
    return c_log_router_set_min_level (router, level);
}

int c_log_get_min_level (CLogLevel* level)
{
    CLogRouter* router = c_log_global_router ();
    if (router == NULL)
        return -1;
    return c_log_router_get_min_level (router, level);
}

int c_log_set_writer (CLogWriter writer, void* userData)
{
    CLogRouter* router = c_log_global_router ();
    if (router == NULL)
        return -1;
    return c_log_router_set_writer (router, writer, userData);
}

int c_log_set_debug_enabled (bool enabled)
{
    gsLogDebugEnabled = enabled;
    return 0;
}

bool c_log_get_debug_enabled (void)
{
    return gsLogDebugEnabled;
}

int c_log_set_debug_domains (const char* domains)
{
    char* copy = NULL;

    if (domains != NULL) {
        copy = c_strdup (domains);
        if (copy == NULL)
            return -1;
    }
    c_free (gsLogDebugDomains);
    gsLogDebugDomains = copy;
    return 0;
}

static bool c_log_debug_domain_matches (const char* domains, CStringView domain)
{
    const char* cursor;

    if (domains == NULL || (domain.data == NULL && domain.size != 0))
        return false;
    cursor = domains;
    while (*cursor != '\0') {
        const char* begin;
        size_t      size;

        while (*cursor == ',' || *cursor == ';' || *cursor == ':' || *cursor == ' ' || *cursor == '\t')
            ++cursor;
        begin = cursor;
        while (*cursor != '\0' && *cursor != ',' && *cursor != ';' && *cursor != ':' && *cursor != ' ' &&
               *cursor != '\t')
            ++cursor;
        size = (size_t)(cursor - begin);
        if ((size == 1 && begin[0] == '*') || (size == 3 && memcmp (begin, "all", 3) == 0))
            return true;
        if (size == domain.size && (size == 0 || memcmp (begin, domain.data, size) == 0))
            return true;
    }
    return false;
}

bool c_log_debug_enabled (CStringView domain)
{
    return gsLogDebugEnabled || c_log_debug_domain_matches (gsLogDebugDomains, domain);
}

int c_log_debug (CStringView domain, CStringView message)
{
    if (!c_log_debug_enabled (domain))
        return 0;
    return c_log (domain, C_LOG_LEVEL_DEBUG, message);
}

void c_log_router_free (CLogRouter* router)
{
    size_t index;
    if (router == NULL)
        return;
    for (index = 0; index < router->size; ++index)
        c_free (router->handlers[index].domain);
    c_free (router->handlers);
    c_free (router);
}

int c_log_router_add (CLogRouter* router, CStringView domain, CLogLevelMask levels, CLogFunc callback, void* userData,
                      uint64_t* handlerId)
{
    CLogHandler* handler;
    size_t       capacity;

    if (router == NULL || (domain.data == NULL && domain.size != 0) || levels == 0 ||
        (levels & (CLogLevelMask)~C_LOG_MASK_ALL) != 0 || callback == NULL || handlerId == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (router->size == router->capacity) {
        capacity = router->capacity == 0 ? 4 : router->capacity * 2;
        if (capacity < router->capacity || c_log_router_reserve (router, capacity) != 0)
            return -1;
    }
    if (router->nextId == 0) {
        errno = EOVERFLOW;
        return -1;
    }
    handler = &router->handlers[router->size];
    handler->domain = domain.data == NULL ? NULL : c_malloc (domain.size + 1);
    if (domain.data != NULL && handler->domain == NULL)
        return -1;
    if (domain.data != NULL) {
        memcpy (handler->domain, domain.data, domain.size);
        handler->domain[domain.size] = '\0';
    }
    handler->id = router->nextId++;
    handler->levels = levels;
    handler->callback = callback;
    handler->userData = userData;
    router->size++;
    *handlerId = handler->id;
    return 0;
}

int c_log_router_remove (CLogRouter* router, uint64_t handlerId)
{
    size_t index;
    if (router == NULL || handlerId == 0) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < router->size; ++index) {
        if (router->handlers[index].id == handlerId) {
            c_free (router->handlers[index].domain);
            if (index + 1 < router->size)
                memmove (&router->handlers[index], &router->handlers[index + 1],
                         (router->size - index - 1) * sizeof (*router->handlers));
            router->size--;
            return 0;
        }
    }
    errno = ENOENT;
    return -1;
}

int c_log_router_set_fatal_mask (CLogRouter* router, CLogLevelMask mask)
{
    if (router == NULL || (mask & (CLogLevelMask)~C_LOG_MASK_ALL) != 0) {
        errno = EINVAL;
        return -1;
    }
    router->fatalMask = mask;
    return 0;
}

int c_log_router_get_fatal_mask (const CLogRouter* router, CLogLevelMask* mask)
{
    if (router == NULL || mask == NULL) {
        errno = EINVAL;
        return -1;
    }
    *mask = router->fatalMask;
    return 0;
}

int c_log_router_set_min_level (CLogRouter* router, CLogLevel level)
{
    if (router == NULL || !c_log_level_valid (level)) {
        errno = EINVAL;
        return -1;
    }
    router->minLevel = level;
    return 0;
}

int c_log_router_get_min_level (const CLogRouter* router, CLogLevel* level)
{
    if (router == NULL || level == NULL) {
        errno = EINVAL;
        return -1;
    }
    *level = router->minLevel;
    return 0;
}

int c_log_router_emit (const CLogRouter* router, CStringView domain, CLogLevel level, CStringView message,
                       const CLogField* fields, size_t count)
{
    size_t        index;
    CLogLevelMask bit;

    if (router == NULL || c_log_validate (domain, level, message, fields, count) != 0)
        return -1;
    if (level > router->minLevel)
        return 0;
    bit = c_log_level_bit (level);
    for (index = 0; index < router->size; ++index) {
        const CLogHandler* handler = &router->handlers[index];
        if ((handler->levels & bit) != 0 && c_log_domain_equal (handler->domain, domain))
            handler->callback (domain, level, message, fields, count, handler->userData);
    }
    if (router->writer != NULL)
        router->writer (domain, level, message, fields, count, router->writerData);
    return 0;
}

int c_log_router_set_writer (CLogRouter* router, CLogWriter writer, void* userData)
{
    if (router == NULL) {
        errno = EINVAL;
        return -1;
    }
    router->writer = writer;
    router->writerData = userData;
    return 0;
}
