#include <clib/atomic.h>
#include <clib/log.h>
#include <clib/thread.h>

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
    CAtomicInt calls;
    CAtomicInt lastLevel;
} LogState;

typedef struct
{
    const CLogRouter* router;
    LogState*         state;
} EmitThreadData;

typedef struct
{
    CStringView domain;
    size_t      count;
} FileWriterThreadData;

static void receive (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields, size_t count,
                     void* userData)
{
    int* called = userData;
    assert (domain.size == 4 && memcmp (domain.data, "test", 4) == 0);
    assert (level == C_LOG_LEVEL_INFO && message.size == 2 && count == 1 && fields[0].name.size == 2);
    *called = 1;
}

static void receive_router (CStringView domain, CLogLevel level, CStringView message, const CLogField* fields,
                            size_t count, void* userData)
{
    LogState* state = userData;
    (void)domain;
    (void)message;
    (void)fields;
    (void)count;
    c_atomic_int_inc (&state->calls);
    c_atomic_int_set (&state->lastLevel, (int32_t)level);
}

static void emit_worker (void* userData)
{
    EmitThreadData* data = userData;
    size_t          index;
    for (index = 0; index < 100; index++)
        assert (c_log_router_emit (data->router, c_string_view_from_cstr ("test"), C_LOG_LEVEL_INFO,
                                   c_string_view_from_cstr ("thread"), NULL, 0) == 0);
}

static void file_writer_worker (void* userData)
{
    FileWriterThreadData* data = userData;
    size_t                index;
    for (index = 0; index < data->count; ++index)
        assert (c_log (data->domain, C_LOG_LEVEL_INFO, c_string_view_from_cstr ("thread")) == 0);
}

static int file_contains (const char* path, const char* needle)
{
    FILE*  stream;
    char   buffer[4096];
    size_t readSize;
    int    found;

    stream = fopen (path, "rb");
    assert (stream != NULL);
    readSize = fread (buffer, 1, sizeof (buffer) - 1, stream);
    buffer[readSize] = '\0';
    found = strstr (buffer, needle) != NULL;
    fclose (stream);
    return found;
}

static size_t file_count_lines (const char* path)
{
    FILE*  stream;
    int    ch;
    size_t lines = 0;

    stream = fopen (path, "rb");
    assert (stream != NULL);
    while ((ch = fgetc (stream)) != EOF) {
        if (ch == '\n')
            ++lines;
    }
    fclose (stream);
    return lines;
}

int main (void)
{
    CLogField field = {c_string_view_from_cstr ("id"), c_string_view_from_cstr ("7")};
    int       called = 0;
    uint64_t  preservedId = 77;
    FILE*     stream;
    char      line[256];
    errno = 0;
    assert (c_log_emit (c_string_view_from_cstr ("test"), C_LOG_LEVEL_INFO, c_string_view_from_cstr ("ok"), NULL, 1,
                        receive, &called) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_log_emit (c_string_view_from_cstr ("test"), (CLogLevel)99, c_string_view_from_cstr ("ok"), NULL, 0,
                        receive, &called) == -1 &&
            errno == EINVAL);
    errno = 0;
    assert (c_log_emit (c_string_view_from_cstr ("test"), C_LOG_LEVEL_INFO, c_string_view_from_cstr ("ok"), NULL, 0,
                        NULL, &called) == -1 &&
            errno == EINVAL);
    assert (c_log_emit (c_string_view_from_cstr ("test"), C_LOG_LEVEL_INFO, c_string_view_from_cstr ("ok"), &field, 1,
                        receive, &called) == 0);
    assert (called == 1);

    {
        LogState      state;
        CLogLevelMask mask;
        CLogLevel     minLevel;
        uint64_t      handlerId;

        c_atomic_int_init (&state.calls, 0);
        c_atomic_int_init (&state.lastLevel, 0);
        assert (c_log_get_always_fatal (&mask) == 0 && mask == C_LOG_MASK_ERROR);
        assert (c_log_set_always_fatal (C_LOG_MASK_ERROR | C_LOG_MASK_CRITICAL) == 0);
        assert (c_log_get_always_fatal (&mask) == 0 && mask == (C_LOG_MASK_ERROR | C_LOG_MASK_CRITICAL));
        assert (c_log_set_writer (receive_router, &state) == 0);
        assert (c_log_structured (c_string_view_from_cstr ("global"), C_LOG_LEVEL_INFO, c_string_view_from_cstr ("one"),
                                  &field, 1) == 0 &&
                c_atomic_int_get (&state.calls) == 1 && c_atomic_int_get (&state.lastLevel) == C_LOG_LEVEL_INFO);
        assert (c_log_set_writer (NULL, NULL) == 0);
        assert (c_log_set_debug_enabled (false) == 0);
        assert (!c_log_get_debug_enabled ());
        assert (c_log_debug (c_string_view_from_cstr ("debug-domain"), c_string_view_from_cstr ("hidden")) == 0);
        assert (c_atomic_int_get (&state.calls) == 1);
        assert (c_log_set_debug_enabled (true) == 0);
        assert (c_log_get_debug_enabled ());
        assert (c_log_set_writer (receive_router, &state) == 0);
        assert (c_log_debug (c_string_view_from_cstr ("debug-domain"), c_string_view_from_cstr ("visible")) == 0);
        assert (c_atomic_int_get (&state.calls) == 2 && c_atomic_int_get (&state.lastLevel) == C_LOG_LEVEL_DEBUG);
        assert (c_log_set_debug_enabled (false) == 0);
        assert (c_log_set_debug_domains ("alpha,beta") == 0);
        assert (c_log_debug_enabled (c_string_view_from_cstr ("alpha")));
        assert (!c_log_debug_enabled (c_string_view_from_cstr ("gamma")));
        assert (c_log_debug (c_string_view_from_cstr ("alpha"), c_string_view_from_cstr ("domain-debug")) == 0);
        assert (c_atomic_int_get (&state.calls) == 3 && c_atomic_int_get (&state.lastLevel) == C_LOG_LEVEL_DEBUG);
        assert (c_log_set_debug_domains (NULL) == 0);
        assert (c_log_set_writer (NULL, NULL) == 0);
        assert (c_log_set_handler (c_string_view_from_cstr ("global"), C_LOG_MASK_WARNING, receive_router, &state,
                                   &handlerId) == 0);
        assert (c_log (c_string_view_from_cstr ("global"), C_LOG_LEVEL_WARNING, c_string_view_from_cstr ("two")) == 0 &&
                c_atomic_int_get (&state.calls) == 4 && c_atomic_int_get (&state.lastLevel) == C_LOG_LEVEL_WARNING);
        assert (c_log_remove_handler (handlerId) == 0);
        errno = 0;
        assert (c_log_remove_handler (handlerId) == -1 && errno == ENOENT);
        assert (c_log_set_always_fatal (C_LOG_MASK_ERROR) == 0);
        assert (c_log_get_min_level (&minLevel) == 0 && minLevel == C_LOG_LEVEL_DEBUG);
        assert (c_log_set_writer (receive_router, &state) == 0);
        assert (c_log_set_min_level (C_LOG_LEVEL_WARNING) == 0);
        assert (c_log_get_min_level (&minLevel) == 0 && minLevel == C_LOG_LEVEL_WARNING);
        assert (c_log (c_string_view_from_cstr ("global"), C_LOG_LEVEL_INFO, c_string_view_from_cstr ("filtered")) ==
                0);
        assert (c_atomic_int_get (&state.calls) == 4);
        assert (c_log (c_string_view_from_cstr ("global"), C_LOG_LEVEL_WARNING, c_string_view_from_cstr ("visible")) ==
                0);
        assert (c_atomic_int_get (&state.calls) == 5 && c_atomic_int_get (&state.lastLevel) == C_LOG_LEVEL_WARNING);
        errno = 0;
        assert (c_log_set_min_level ((CLogLevel)99) == -1 && errno == EINVAL);
        assert (c_log_set_min_level (C_LOG_LEVEL_DEBUG) == 0);
        assert (c_log_set_writer (NULL, NULL) == 0);
    }
    assert (strcmp (c_log_level_to_string (C_LOG_LEVEL_WARNING), "WARNING") == 0);
    stream = tmpfile ();
    assert (stream != NULL);
    c_log_write_text (c_string_view_from_cstr ("text-domain"), C_LOG_LEVEL_WARNING, c_string_view_from_cstr ("text"),
                      &field, 1, stream);
    rewind (stream);
    assert (fgets (line, sizeof (line), stream) == line);
    assert (strstr (line, "text-domain") != NULL && strstr (line, "WARNING") != NULL &&
            strstr (line, "text") != NULL && strstr (line, "id=7") != NULL);
    fclose (stream);

    {
        const char*           rotatePath = "/tmp/clib-log-rotate-test.log";
        const char*           threadPath = "/tmp/clib-log-thread-test.log";
        CLogFileWriter*       writer;
        CThread*              threads[4];
        FileWriterThreadData  threadData;
        size_t                index;

        remove (rotatePath);
        writer = c_log_file_writer_new (rotatePath, 80);
        assert (writer != NULL);
        assert (c_log_set_writer (c_log_file_writer_write, writer) == 0);
        assert (c_log (c_string_view_from_cstr ("file"), C_LOG_LEVEL_INFO,
                       c_string_view_from_cstr (
                           "abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz")) == 0);
        assert (c_log (c_string_view_from_cstr ("file"), C_LOG_LEVEL_INFO, c_string_view_from_cstr ("after-clear")) ==
                0);
        assert (c_log_set_writer (NULL, NULL) == 0);
        c_log_file_writer_free (writer);
        assert (file_contains (rotatePath, "after-clear"));
        assert (!file_contains (rotatePath, "abcdefghijklmnopqrstuvwxyz"));
        remove (rotatePath);

        remove (threadPath);
        writer = c_log_file_writer_new (threadPath, 0);
        assert (writer != NULL);
        assert (c_log_set_writer (c_log_file_writer_write, writer) == 0);
        threadData.domain = c_string_view_from_cstr ("file-thread");
        threadData.count = 50;
        for (index = 0; index < 4; ++index) {
            threads[index] = c_thread_new (file_writer_worker, &threadData);
            assert (threads[index] != NULL);
        }
        for (index = 0; index < 4; ++index) {
            assert (c_thread_join (threads[index]));
            assert (c_thread_free (threads[index]));
        }
        assert (c_log_set_writer (NULL, NULL) == 0);
        c_log_file_writer_free (writer);
        assert (file_count_lines (threadPath) == 200);
        remove (threadPath);
    }

    {
        CLogRouter*    router = c_log_router_new ();
        LogState       state;
        CLogLevelMask  mask;
        CLogLevel      minLevel;
        uint64_t       firstId;
        uint64_t       secondId;
        CThread*       threads[4];
        EmitThreadData threadData;
        size_t         index;

        assert (router != NULL);
        c_atomic_int_init (&state.calls, 0);
        c_atomic_int_init (&state.lastLevel, C_LOG_LEVEL_INFO);
        errno = 0;
        assert (c_log_router_add (router, c_string_view_from_cstr ("test"), 0, receive_router, &state, &preservedId) ==
                    -1 &&
                errno == EINVAL && preservedId == 77);
        errno = 0;
        assert (c_log_router_set_fatal_mask (router, C_LOG_MASK_ALL << 1) == -1 && errno == EINVAL);
        errno = 0;
        assert (c_log_router_get_fatal_mask (router, NULL) == -1 && errno == EINVAL);
        assert (c_log_router_get_fatal_mask (router, &mask) == 0 && mask == C_LOG_MASK_ERROR);
        assert (c_log_router_get_min_level (router, &minLevel) == 0 && minLevel == C_LOG_LEVEL_DEBUG);
        assert (c_log_router_add (router, c_string_view_from_cstr ("test"), C_LOG_MASK_INFO, receive_router, &state,
                                  &firstId) == 0);
        assert (c_log_router_add (router, (CStringView){NULL, 0}, C_LOG_MASK_WARNING, receive_router, &state,
                                  &secondId) == 0);
        assert (firstId != secondId);
        assert (c_log_router_emit (router, c_string_view_from_cstr ("test"), C_LOG_LEVEL_INFO,
                                   c_string_view_from_cstr ("one"), NULL, 0) == 0 &&
                c_atomic_int_get (&state.calls) == 1 && c_atomic_int_get (&state.lastLevel) == C_LOG_LEVEL_INFO);
        assert (c_log_router_emit (router, c_string_view_from_cstr ("other"), C_LOG_LEVEL_INFO,
                                   c_string_view_from_cstr ("two"), NULL, 0) == 0 &&
                c_atomic_int_get (&state.calls) == 1);
        assert (c_log_router_emit (router, c_string_view_from_cstr ("other"), C_LOG_LEVEL_WARNING,
                                   c_string_view_from_cstr ("three"), NULL, 0) == 0 &&
                c_atomic_int_get (&state.calls) == 2 && c_atomic_int_get (&state.lastLevel) == C_LOG_LEVEL_WARNING);
        assert (c_log_router_set_min_level (router, C_LOG_LEVEL_WARNING) == 0);
        assert (c_log_router_get_min_level (router, &minLevel) == 0 && minLevel == C_LOG_LEVEL_WARNING);
        assert (c_log_router_emit (router, c_string_view_from_cstr ("test"), C_LOG_LEVEL_INFO,
                                   c_string_view_from_cstr ("filtered"), NULL, 0) == 0 &&
                c_atomic_int_get (&state.calls) == 2);
        assert (c_log_router_emit (router, c_string_view_from_cstr ("other"), C_LOG_LEVEL_WARNING,
                                   c_string_view_from_cstr ("visible"), NULL, 0) == 0 &&
                c_atomic_int_get (&state.calls) == 3 && c_atomic_int_get (&state.lastLevel) == C_LOG_LEVEL_WARNING);
        errno = 0;
        assert (c_log_router_set_min_level (router, (CLogLevel)99) == -1 && errno == EINVAL);
        assert (c_log_router_set_min_level (router, C_LOG_LEVEL_DEBUG) == 0);
        errno = 0;
        assert (c_log_router_emit (router, c_string_view_from_cstr ("test"), C_LOG_LEVEL_INFO,
                                   c_string_view_from_cstr ("invalid"), NULL, 1) == -1 &&
                errno == EINVAL);
        threadData.router = router;
        threadData.state = &state;
        for (index = 0; index < 4; index++) {
            threads[index] = c_thread_new (emit_worker, &threadData);
            assert (threads[index] != NULL);
        }
        for (index = 0; index < 4; index++) {
            assert (c_thread_join (threads[index]));
            assert (c_thread_free (threads[index]));
        }
        assert (c_atomic_int_get (&state.calls) == 403);
        assert (c_log_router_set_fatal_mask (router, C_LOG_MASK_ERROR | C_LOG_MASK_CRITICAL) == 0);
        assert (c_log_router_get_fatal_mask (router, &mask) == 0 && mask == (C_LOG_MASK_ERROR | C_LOG_MASK_CRITICAL));
        assert (c_log_router_remove (router, firstId) == 0);
        errno = 0;
        assert (c_log_router_remove (router, firstId) == -1 && errno == ENOENT);
        c_log_router_free (router);
    }
    return 0;
}
