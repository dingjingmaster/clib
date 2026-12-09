#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX sleep declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include <clib/context.h>
#include <clib/source.h>
#include <clib/thread.h>
#include <clib/time.h>

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#endif

static void wait_milliseconds (uint32_t milliseconds)
{
#if defined(_WIN32)
    Sleep (milliseconds);
#else
    struct timespec delay = {(time_t)(milliseconds / 1000), (long)(milliseconds % 1000) * 1000000L};

    (void)nanosleep (&delay, NULL);
#endif
}

static bool repeat_three_times (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return *count < 3;
}

static bool always_repeat (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return true;
}

static bool unexpected (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return false;
}

static bool custom_callback (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return true;
}

static bool extended_prepare (CSource* source, int64_t* timeoutUs, void* userData)
{
    (void)source;
    *(int*)userData += 1;
    *timeoutUs = 1000;
    return false;
}

static bool extended_check (CSource* source, void* userData)
{
    (void)source;
    *(int*)userData += 1;
    return true;
}

static bool extended_never_ready_prepare (CSource* source, int64_t* timeoutUs, void* userData)
{
    (void)source;
    (void)userData;
    *timeoutUs = 1000000;
    return false;
}

static bool extended_never_ready_check (CSource* source, void* userData)
{
    (void)source;
    (void)userData;
    return false;
}

static bool extended_dispatch (CSource* source, void* userData)
{
    (void)source;
    *(int*)userData += 1;
    return false;
}

typedef struct
{
    int prepares;
    int dispatches;
    int callbacks;
    int destroyed;
} CallbackSourceState;

typedef struct
{
    CContext* context;
    int       dispatches;
    int       nestedIterations;
} NestedIterationState;

static bool callback_source_prepare (CSource* source, int64_t* timeoutUs, void* userData)
{
    CallbackSourceState* state = (CallbackSourceState*)userData;

    assert (source != NULL);
    ++state->prepares;
    *timeoutUs = 0;
    return true;
}

static bool callback_source_dispatch (CSource* source, CSourceFunc callback, void* callbackData, void* userData)
{
    CallbackSourceState* state = (CallbackSourceState*)userData;

    assert (source != NULL);
    assert (callback != NULL);
    assert (callbackData == state);
    ++state->dispatches;
    return callback (callbackData);
}

static bool callback_source_dispatch_allows_null (CSource* source, CSourceFunc callback, void* callbackData,
                                                  void* userData)
{
    CallbackSourceState* state = (CallbackSourceState*)userData;

    assert (source != NULL);
    assert (callback == NULL);
    assert (callbackData == NULL);
    ++state->dispatches;
    return false;
}

static bool callback_source_run (void* userData)
{
    CallbackSourceState* state = (CallbackSourceState*)userData;

    ++state->callbacks;
    return false;
}

static bool nested_iteration_callback (void* userData)
{
    NestedIterationState* state = (NestedIterationState*)userData;

    ++state->dispatches;
    if (state->dispatches == 1 && c_context_iteration (state->context, false))
        ++state->nestedIterations;
    return false;
}

static void extended_destroy (void* userData)
{
    *(int*)userData += 100;
}

static void callback_source_destroy (void* userData)
{
    CallbackSourceState* state = (CallbackSourceState*)userData;

    ++state->destroyed;
}

static void source_dispose (CSource* source, void* userData)
{
    int* count = (int*)userData;

    assert (source != NULL);
    ++*count;
}

static bool stop_signal (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return false;
}

static bool record_source_event (void* userData)
{
    int* events = (int*)userData;

    events[0] = 1;
    return false;
}

static void record_context_event (void* userData)
{
    int* events = (int*)userData;

    events[1] = 2;
}

static void child_exit (int exitCode, void* userData)
{
    int* result = (int*)userData;

    *result = exitCode;
}

static void child_watch_exit (CPid pid, int exitCode, void* userData)
{
    int* result = (int*)userData;

    assert (pid > 0);
    *result = exitCode;
}

typedef struct
{
    CSource* source;
    CThread* worker;
    bool     destroyed;
} ConcurrentDestroy;

typedef struct
{
    CContext* context;
    int       taskCount;
    int*      invoked;
    bool      failed;
} ConcurrentInvoke;

typedef struct
{
    int values[2];
    int count;
} SourceOrder;

typedef struct
{
    SourceOrder* order;
    int          value;
} SourceOrderArg;

#if !defined(_WIN32)
typedef struct
{
    int      writeFd;
    uint32_t delayMs;
} DelayedPipeWrite;
#endif

static void record_invoked_task (void* userData)
{
    int* count = (int*)userData;

    ++*count;
}

static bool record_source_order (void* userData)
{
    SourceOrderArg* argument = (SourceOrderArg*)userData;

    argument->order->values[argument->order->count++] = argument->value;
    return false;
}

static bool record_extended_source_order (CSource* source, void* userData)
{
    (void)source;
    return record_source_order (userData);
}

#if !defined(_WIN32)
static void delayed_pipe_write (void* userData)
{
    DelayedPipeWrite* state = (DelayedPipeWrite*)userData;

    wait_milliseconds (state->delayMs);
    assert (write (state->writeFd, "z", 1) == 1);
}
#endif

static bool request_repeat (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return true;
}

typedef struct
{
    int      refs;
    int      unrefs;
    int      value;
    CSource* observed;
} IndirectCallbackState;

static void indirect_callback_ref (void* callbackData)
{
    IndirectCallbackState* state = (IndirectCallbackState*)callbackData;

    ++state->refs;
}

static void indirect_callback_unref (void* callbackData)
{
    IndirectCallbackState* state = (IndirectCallbackState*)callbackData;

    ++state->unrefs;
}

static bool indirect_callback_run (void* userData)
{
    IndirectCallbackState* state = (IndirectCallbackState*)userData;

    state->observed = c_source_get_current ();
    ++state->value;
    return false;
}

static bool indirect_callback_get (void* callbackData, CSource* source, CSourceFunc* func, void** userData)
{
    IndirectCallbackState* state = (IndirectCallbackState*)callbackData;

    assert (source != NULL);
    assert (func != NULL);
    assert (userData != NULL);
    *func = indirect_callback_run;
    *userData = state;
    return true;
}

typedef struct
{
    CSource* source;
    int      observed;
} CurrentSourceState;

typedef struct
{
    int parentCount;
    int childCount;
} ChildSourceState;

static bool inspect_current_source (void* userData)
{
    CurrentSourceState* state = (CurrentSourceState*)userData;

    assert (c_source_get_current () == state->source);
    assert (c_context_depth () > 0);
    ++state->observed;
    return false;
}

static bool funcs_prepare_ready (CSource* source, int64_t* timeoutUs, void* userData)
{
    (void)source;
    (void)userData;
    *timeoutUs = 0;
    return true;
}

static bool funcs_dispatch_once (CSource* source, void* userData)
{
    int* count = (int*)userData;

    assert (c_source_get_current () == source);
    ++*count;
    return false;
}

static bool funcs_prepare_wait (CSource* source, int64_t* timeoutUs, void* userData)
{
    (void)source;
    (void)userData;
    *timeoutUs = 1000000;
    return false;
}

static bool child_source_parent_dispatch (CSource* source, void* userData)
{
    ChildSourceState* state = (ChildSourceState*)userData;

    assert (c_source_get_current () == source);
    ++state->parentCount;
    return false;
}

static bool child_source_child_dispatch (CSource* source, void* userData)
{
    ChildSourceState* state = (ChildSourceState*)userData;

    (void)source;
    ++state->childCount;
    return false;
}

static void destroy_source_worker (void* userData)
{
    ConcurrentDestroy* state = (ConcurrentDestroy*)userData;

    state->destroyed = c_source_destroy (state->source);
}

static bool destroy_periodic_from_worker (void* userData)
{
    ConcurrentDestroy* state = (ConcurrentDestroy*)userData;

    state->worker = c_thread_new (destroy_source_worker, state);
    assert (state->worker != NULL);
    wait_milliseconds (5);
    return false;
}

static void invoke_context_worker (void* userData)
{
    ConcurrentInvoke* state = (ConcurrentInvoke*)userData;
    int               index;

    for (index = 0; index < state->taskCount; ++index) {
        if (!c_context_invoke (state->context, record_invoked_task, state->invoked)) {
            state->failed = true;
            return;
        }
    }
}

static bool non_reentrant_periodic (void* userData)
{
    int* state = (int*)userData;
    int  wasRunning = state[1];

    assert (wasRunning == 0);
    state[1] = 1;
    wait_milliseconds (2);
    ++state[0];
    state[1] = 0;
    return state[0] < 3;
}

int main (void)
{
    CContext* context;
    CSource*  source;
    CProcess* process;
    int       count = 0;
    int       exitCode = -1;
    int       periodicCount = 0;
    int       signalCount = 0;
    int       customCount = 0;
    int       childWatchCount = 0;
    uint32_t  sourceId;
    int64_t   timeUs = 0;
    uint64_t  timeNs = 0;

    context = c_context_new ();
    assert (context != NULL);
    assert (c_context_push_thread_default (context));
    errno = 0;
    assert (c_source_new_idle (NULL, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_custom (NULL, custom_callback, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_extended (NULL, NULL, NULL, extended_dispatch, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_poll (NULL, 0, C_POLL_IN, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_timeout (NULL, 0, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_readable (NULL, 0, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_writable (NULL, 0, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_signal (NULL, 1, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_periodic (NULL, 1, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_idle (context, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_custom (context, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_extended (context, NULL, NULL, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_poll (context, 0, C_POLL_IN, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_timeout (context, 0, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_readable (context, 0, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_writable (context, 0, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_signal (context, 1, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_periodic (context, 1, NULL, NULL) == NULL && errno == EINVAL);
#if defined(_WIN32)
    {
        const char* executable = "cmd.exe";
        const char* arguments[] = {"cmd.exe", "/C", "exit", "3", NULL};

        process = c_process_spawn (executable, arguments, 4);
    }
#else
    {
        const char* executable = "/bin/sh";
        const char* arguments[] = {"sh", "-c", "exit 3", NULL};

        process = c_process_spawn (executable, arguments, 3);
    }
#endif
    assert (process != NULL);
    sourceId = c_child_watch_add_full (-2, process, child_exit, &childWatchCount, NULL, NULL);
    assert (sourceId != 0);
    for (count = 0; childWatchCount == 0 && count < 50; ++count)
        (void)c_context_iteration_timeout (c_context_default (), 100);
    assert (childWatchCount == 3);
    errno = 0;
    assert (!c_source_remove (sourceId) && errno == ENOENT);
    assert (c_process_free (process));
#if !defined(_WIN32)
    {
        pid_t pid = fork ();

        assert (pid >= 0);
        if (pid == 0)
            _exit (5);
        childWatchCount = 0;
        sourceId = c_child_watch_pid_add_full (-2, (CPid)pid, child_watch_exit, &childWatchCount, NULL, NULL);
        assert (sourceId != 0);
        for (count = 0; childWatchCount == 0 && count < 50; ++count)
            (void)c_context_iteration_timeout (c_context_default (), 100);
        assert (childWatchCount == 5);
    }
    {
        pid_t pid = fork ();

        assert (pid >= 0);
        if (pid == 0)
            _exit (6);
        childWatchCount = 0;
        source = c_child_watch_source_new (context, (CPid)pid, child_watch_exit, &childWatchCount);
        assert (source != NULL);
        for (count = 0; childWatchCount == 0 && count < 50; ++count)
            (void)c_context_iteration_timeout (context, 100);
        assert (childWatchCount == 6);
        assert (c_source_destroy (source));
    }
    {
        pid_t pid = fork ();

        assert (pid >= 0);
        if (pid == 0)
            _exit (7);
        childWatchCount = 0;
        source = c_child_watch_pid_source_new ((CPid)pid);
        assert (source != NULL);
        assert (c_source_set_callback (source, (CSourceFunc)(void (*) (void))child_watch_exit, &childWatchCount, NULL));
        sourceId = c_source_attach_to_context (source, context);
        assert (sourceId != 0);
        for (count = 0; childWatchCount == 0 && count < 50; ++count)
            (void)c_context_iteration_timeout (context, 100);
        assert (childWatchCount == 7);
        c_source_unref (source);
    }
#endif
    errno = 0;
    assert (c_source_new_poll (context, -1, C_POLL_IN, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_poll (context, 0, 0, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_timeout (context, 0, NULL, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_readable (context, -1, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_writable (context, -1, unexpected, NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (c_source_new_signal (context, 0, unexpected, NULL) == NULL && errno == EINVAL);
    source = c_source_new_custom (context, custom_callback, &customCount);
    assert (source != NULL);
    errno = 0;
    assert (c_source_get_context (NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (!c_source_is_attached (NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_source_get_poll_fd (NULL, NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_source_trigger (NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_source_set_priority (NULL, 0) && errno == EINVAL);
    errno = 0;
    assert (!c_source_get_priority (NULL, NULL) && errno == EINVAL);
    assert (c_source_trigger (source));
    assert (c_context_iteration (context, false));
    assert (customCount == 1);
    assert (c_source_destroy (source));

    {
        const char* sourceName = NULL;
        int         disposeCount = 0;
        int64_t     sourceTime = 0;

        source = c_source_new_custom (context, custom_callback, &customCount);
        assert (source != NULL);
        assert (c_source_set_static_name (source, "static-source"));
        assert (c_source_get_name (source, &sourceName) && strcmp (sourceName, "static-source") == 0);
        assert (c_source_get_time (source, &sourceTime) && sourceTime > 0);
        assert (c_source_set_dispose_function (source, source_dispose, &disposeCount));
        assert (c_source_destroy (source));
        assert (disposeCount == 1);
    }

    {
        int     autoCount = 0;
        int64_t started;
        int64_t finished;

        source = c_source_new_extended (context, extended_prepare, extended_check, extended_dispatch, &autoCount);
        assert (source != NULL);
        assert (c_context_pending (context));
        assert (c_time_monotonic_us (&started) == 0);
        assert (c_context_poll (context, NULL, 0, 1000) == 0);
        assert (c_time_monotonic_us (&finished) == 0 && finished - started < 500000);
        assert (c_context_iteration_timeout (context, 0));
        assert (autoCount == 7);
        assert (c_source_destroy (source));
    }
    {
        int     extendedCount = 0;
        int64_t timeoutUs = 0;
        bool    ready = true;
        source = c_source_new_extended (context, extended_prepare, extended_check, extended_dispatch, &extendedCount);
        assert (source != NULL);
        assert (c_source_get_context (source) == context && c_source_is_attached (source));
        timeoutUs = 77;
        ready = false;
        errno = 0;
        assert (!c_source_prepare (source, NULL, &ready) && errno == EINVAL && !ready);
        errno = 0;
        assert (!c_source_prepare (source, &timeoutUs, NULL) && errno == EINVAL && timeoutUs == 77);
        errno = 0;
        assert (!c_source_query (source, NULL, &ready) && errno == EINVAL && !ready);
        errno = 0;
        assert (!c_source_query (source, &timeoutUs, NULL) && errno == EINVAL && timeoutUs == 77);
        errno = 0;
        assert (!c_source_check (source, NULL) && errno == EINVAL);
        assert (c_source_query (source, &timeoutUs, &ready) && ready && timeoutUs == 1000 && extendedCount == 2);
        assert (c_source_prepare (source, &timeoutUs, &ready) && !ready && timeoutUs == 1000);
        assert (c_source_check (source, &ready) && ready);
        assert (c_source_set_ready_time (source, 1234));
        assert (c_source_set_ready_time_ns (source, 1234000));
        errno = 0;
        assert (!c_source_get_ready_time (source, NULL) && errno == EINVAL);
        errno = 0;
        assert (!c_source_get_poll_fd (source, NULL) && errno == EINVAL);
        errno = 0;
        assert (!c_source_get_priority (source, NULL) && errno == EINVAL);
        assert (c_source_get_ready_time (source, &timeoutUs) && timeoutUs == 1234);
        assert (c_source_get_ready_time_ns (source, &timeoutUs) && timeoutUs == 1234000);
        assert (!c_source_get_can_recurse (source));
        assert (c_source_set_can_recurse (source, true));
        assert (c_source_get_can_recurse (source));
        assert (c_source_detach (source));
        assert (!c_source_is_attached (source));
        errno = 0;
        assert (!c_source_detach (source) && errno == EALREADY);
        assert (!c_source_trigger (source) && errno == EPIPE);
        assert (c_source_attach (source));
        assert (c_source_is_attached (source));
        errno = 0;
        assert (!c_source_attach (source) && errno == EALREADY);
        assert (c_source_trigger (source));
        assert (c_context_iteration (context, false));
        assert (extendedCount == 5);
        assert (c_source_destroy (source));
    }
    {
        bool    ready = false;
        int64_t timeoutUs;
        source = c_source_new_extended (context, extended_never_ready_prepare, extended_never_ready_check,
                                        extended_dispatch, NULL);
        assert (source != NULL);
        assert (c_source_set_ready_time (source, 0));
        timeoutUs = -1;
        assert (c_source_query (source, &timeoutUs, &ready) && ready && timeoutUs == 0);
        assert (c_source_destroy (source));
    }
    {
        int destroyCount = 0;
        source = c_source_new_extended_full (context, NULL, NULL, extended_dispatch, &destroyCount, extended_destroy);
        assert (source != NULL);
        assert (c_source_trigger (source));
        assert (c_context_iteration (context, false));
        assert (destroyCount == 1);
        assert (c_source_destroy (source));
        assert (destroyCount == 101);
    }
#if !defined(_WIN32)
    {
        CSourceFuncs funcs = {funcs_prepare_wait, NULL, funcs_dispatch_once, NULL};
        CPollFd      pollFd;
        CPollFd      secondPollFd;
        CPollFd      queryFds[4];
        CPollFd      snapshot;
        int          descriptors[2];
        int          secondDescriptors[2];
        int          pollCount = 0;
        int64_t      queryTimeoutUs = 0;
        size_t       queryRequired = 0;
        int          queryCount;

        assert (pipe (descriptors) == 0);
        assert (pipe (secondDescriptors) == 0);
        source = c_source_new (context, &funcs, &pollCount);
        assert (source != NULL);
        pollFd.handle = descriptors[0];
        pollFd.events = C_POLL_IN;
        pollFd.revents = 0;
        secondPollFd.handle = secondDescriptors[0];
        secondPollFd.events = C_POLL_IN;
        secondPollFd.revents = 0;
        assert (c_source_add_poll (source, &pollFd));
        assert (c_source_add_poll (source, &secondPollFd));
        assert (c_source_get_poll_fd (source, &snapshot));
        assert (snapshot.handle == descriptors[0] && snapshot.events == C_POLL_IN);
        queryCount = c_context_query (context, 0, &queryTimeoutUs, queryFds, sizeof (queryFds) / sizeof (queryFds[0]),
                                      &queryRequired);
        assert (queryCount == 3);
        assert (queryRequired == 3);
        assert (queryFds[1].handle == descriptors[0] && queryFds[1].events == C_POLL_IN);
        assert (queryFds[2].handle == secondDescriptors[0] && queryFds[2].events == C_POLL_IN);
        assert (write (secondDescriptors[1], "x", 1) == 1);
        assert (c_context_iteration_timeout (context, 100));
        assert (pollCount == 1);
        assert (pollFd.revents == 0);
        assert ((secondPollFd.revents & C_POLL_IN) != 0);
        assert (c_source_remove_poll (source, &secondPollFd));
        assert (c_source_remove_poll (source, &pollFd));
        assert (c_source_destroy (source));
        assert (close (descriptors[0]) == 0);
        assert (close (descriptors[1]) == 0);
        assert (close (secondDescriptors[0]) == 0);
        assert (close (secondDescriptors[1]) == 0);
    }
    {
        CSourceFuncs     funcs = {funcs_prepare_wait, NULL, funcs_dispatch_once, NULL};
        CPollFd          pollFd;
        DelayedPipeWrite writeState;
        CThread*         writer;
        int              descriptors[2];
        int              pollCount = 0;
        int64_t          startUs;
        int64_t          endUs;

        assert (pipe (descriptors) == 0);
        source = c_source_new (context, &funcs, &pollCount);
        assert (source != NULL);
        pollFd.handle = descriptors[0];
        pollFd.events = C_POLL_IN;
        pollFd.revents = 0;
        assert (c_source_add_poll (source, &pollFd));
        writeState.writeFd = descriptors[1];
        writeState.delayMs = 20;
        writer = c_thread_new (delayed_pipe_write, &writeState);
        assert (writer != NULL);
        assert (c_time_monotonic_us (&startUs) == 0);
        assert (c_context_iteration (context, true));
        assert (c_time_monotonic_us (&endUs) == 0);
        assert (pollCount == 1);
        assert (endUs - startUs < 250000);
        assert (c_thread_join (writer));
        assert (c_thread_free (writer));
        assert (c_source_remove_poll (source, &pollFd));
        assert (c_source_destroy (source));
        assert (close (descriptors[0]) == 0);
        assert (close (descriptors[1]) == 0);
    }
    {
        CSourceFuncs   funcs = {funcs_prepare_wait, NULL, funcs_dispatch_once, NULL};
        CPollFd        queryFds[4];
        CSourcePollTag tag;
        CSourcePollTag secondTag;
        short          revents = 0;
        short          secondRevents = 0;
        int            descriptors[2];
        int            secondDescriptors[2];
        int            unixCount = 0;
        int64_t        queryTimeoutUs = 0;
        size_t         queryRequired = 0;
        int            queryCount;

        assert (pipe (descriptors) == 0);
        assert (pipe (secondDescriptors) == 0);
        source = c_source_new (context, &funcs, &unixCount);
        assert (source != NULL);
        tag = c_source_add_unix_fd (source, descriptors[0], C_POLL_IN);
        assert (tag != NULL);
        secondTag = c_source_add_unix_fd (source, secondDescriptors[0], C_POLL_IN);
        assert (secondTag != NULL && secondTag != tag);
        queryCount = c_context_query (context, 0, &queryTimeoutUs, queryFds, sizeof (queryFds) / sizeof (queryFds[0]),
                                      &queryRequired);
        assert (queryCount == 3);
        assert (queryRequired == 3);
        assert (queryFds[1].handle == descriptors[0] && queryFds[1].events == C_POLL_IN);
        assert (queryFds[2].handle == secondDescriptors[0] && queryFds[2].events == C_POLL_IN);
        assert (write (secondDescriptors[1], "y", 1) == 1);
        assert (c_source_query_unix_fd (source, tag, &revents));
        assert (c_source_query_unix_fd (source, secondTag, &secondRevents));
        assert (revents == 0);
        assert ((secondRevents & C_POLL_IN) != 0);
        c_source_modify_unix_fd (source, tag, C_POLL_OUT);
        assert (c_source_query_unix_fd (source, tag, &revents));
        c_source_remove_unix_fd (source, secondTag);
        c_source_remove_unix_fd (source, tag);
        assert (c_source_destroy (source));
        assert (close (descriptors[0]) == 0);
        assert (close (descriptors[1]) == 0);
        assert (close (secondDescriptors[0]) == 0);
        assert (close (secondDescriptors[1]) == 0);
    }
#endif
    {
        CSourceFuncs     parentFuncs = {funcs_prepare_wait, NULL, child_source_parent_dispatch, NULL};
        CSourceFuncs     childFuncs = {funcs_prepare_ready, NULL, child_source_child_dispatch, NULL};
        ChildSourceState state = {0, 0};
        CSource*         child;

        child = c_source_new (context, &childFuncs, &state);
        assert (child != NULL);
        source = c_source_new (context, &parentFuncs, &state);
        assert (source != NULL);
        assert (c_source_add_child_source (source, child));
        assert (c_context_iteration (context, false));
        assert (state.parentCount == 1);
        assert (state.childCount == 0);
        assert (c_source_remove_child_source (source, child));
        assert (c_source_destroy (source));
        assert (c_source_destroy (child));
    }
#if !defined(_WIN32)
    {
        int     descriptors[2];
        int     events[1] = {0};
        ssize_t written;

        assert (pipe (descriptors) == 0);
        source = c_source_new_poll (context, descriptors[0], C_POLL_IN, record_source_event, events);
        assert (source != NULL);
        {
            CPollFd pollFd;
            assert (c_source_get_poll_fd (source, &pollFd) && pollFd.handle == descriptors[0] &&
                    pollFd.events == C_POLL_IN && pollFd.revents == 0);
        }
        written = write (descriptors[1], "x", 1);
        assert (written == 1);
        assert (c_context_iteration (context, true));
        assert (events[0] == 1);
        assert (c_source_destroy (source));
        close (descriptors[0]);
        close (descriptors[1]);
    }
    {
        int      descriptors[2];
        int      eventCount = 0;
        ssize_t  written;
        CSource* readable;
        CSource* writable;
        CPollFd  pollFd;

        assert (pipe (descriptors) == 0);
        readable = c_source_new_readable (context, descriptors[0], record_source_event, &eventCount);
        assert (readable != NULL);
        assert (c_source_get_poll_fd (readable, &pollFd) && pollFd.events == (C_POLL_IN | C_POLL_ERR | C_POLL_HUP));
        written = write (descriptors[1], "x", 1);
        assert (written == 1);
        assert (c_source_destroy (readable));
        writable = c_source_new_writable (context, descriptors[1], record_source_event, &eventCount);
        assert (writable != NULL);
        assert (c_source_get_poll_fd (writable, &pollFd) && pollFd.events == (C_POLL_OUT | C_POLL_ERR | C_POLL_HUP));
        assert (c_source_destroy (writable));
        close (descriptors[0]);
        close (descriptors[1]);
    }
    {
        int      descriptors[2];
        int64_t  started;
        int64_t  finished;
        CSource* readable;

        assert (pipe (descriptors) == 0);
        readable = c_source_new_readable (context, descriptors[0], record_source_event, NULL);
        assert (readable != NULL);
        assert (c_time_monotonic_us (&started) == 0);
        assert (c_source_destroy (readable));
        assert (c_time_monotonic_us (&finished) == 0 && finished - started < 500000);
        close (descriptors[0]);
        close (descriptors[1]);
    }
#endif
    assert (c_context_pop_thread_default (context));
    assert (c_context_free (context));
    context = c_context_new ();
    assert (context != NULL);
    source = c_source_new_custom (context, custom_callback, &customCount);
    assert (source != NULL);
    sourceId = c_source_get_id (source);
    assert (sourceId != 0 && !c_source_destroy_with_id (source, sourceId + 1) && errno == EINVAL);
    assert (c_source_destroy_by_id (sourceId));
    errno = 0;
    assert (!c_source_destroy_by_id (sourceId) && errno == ENOENT);
    count = 0;
    source = c_source_new_idle (context, repeat_three_times, &count);
    assert (source != NULL);
    {
        int       priority;
        CPollFd   pollFd = {(intptr_t)11, C_POLL_OUT, C_POLL_IN};
        int64_t   readyTime = 123;
        CContext* duplicatedContext;

        assert (c_source_get_priority (source, &priority) && priority == 0);
        assert (c_source_set_priority (source, -7) && c_source_get_priority (source, &priority) && priority == -7);
        duplicatedContext = c_source_dup_context (source);
        assert (duplicatedContext == context);
        c_context_unref (duplicatedContext);
        errno = 0;
        assert (!c_source_attach (source) && errno == EINVAL);
        errno = 0;
        assert (!c_source_detach (source) && errno == EINVAL);
        errno = 0;
        assert (!c_source_set_ready_time (source, 456) && errno == EINVAL);
        errno = 0;
        assert (!c_source_get_poll_fd (source, &pollFd) && errno == ENOTSUP && pollFd.handle == (intptr_t)11 &&
                pollFd.events == C_POLL_OUT && pollFd.revents == C_POLL_IN);
        errno = 0;
        assert (!c_source_get_ready_time (source, &readyTime) && errno == EINVAL && readyTime == 123);
    }
    assert (c_context_iteration (context, false));
    assert (c_context_iteration (context, false));
    assert (c_context_iteration (context, false));
    assert (count == 3);
    assert (c_source_destroy (source));
    {
        int convenienceCount = 0;
        int destroyCount = 0;

        sourceId = c_idle_add_full (-1, unexpected, &convenienceCount, extended_destroy, &destroyCount);
        assert (sourceId != 0);
        assert (c_context_iteration_timeout (c_context_default (), 100));
        assert (convenienceCount == 1 && destroyCount == 100);
        convenienceCount = 0;
        sourceId = c_timeout_add_full (-1, 1, unexpected, &convenienceCount, extended_destroy, &destroyCount);
        assert (sourceId != 0);
        assert (c_context_iteration_timeout (c_context_default (), 100));
        assert (convenienceCount == 1 && destroyCount == 200);
        convenienceCount = 0;
        sourceId = c_timeout_add_seconds (1, unexpected, &convenienceCount);
        assert (sourceId != 0);
        assert (c_source_remove (sourceId));
    }
    assert (c_source_destroy (NULL));
    errno = 0;
    assert (!c_source_get_poll_fd (NULL, NULL) && errno == EINVAL);
    source = c_source_new_timeout (context, 1, unexpected, &count);
    assert (source != NULL);
    assert (c_context_iteration (context, true));
    assert (count == 4);
    assert (c_source_destroy (source));
    source = c_source_new_timeout_seconds (context, 1, unexpected, &count);
    assert (source != NULL);
    assert (c_context_iteration_timeout (context, 1500));
    assert (count == 5);
    assert (c_source_destroy (source));
    source = c_source_new_timeout (context, 20, unexpected, &count);
    assert (source != NULL);
    assert (c_source_destroy (source));
    assert (!c_context_iteration (context, false));
    source = c_source_new_idle (context, unexpected, &count);
    assert (source != NULL);
    assert (c_source_destroy (source));
    assert (c_context_iteration (context, false));
    assert (count == 5);
    source = c_source_new_idle_once (context, always_repeat, &count);
    assert (source != NULL);
    assert (c_context_iteration (context, false));
    assert (!c_context_iteration (context, false));
    assert (count == 6);
    assert (c_source_destroy (source));
    {
#if defined(_WIN32)
        HANDLE readHandle;
        HANDLE writeHandle;
        HANDLE writableHandle;
        DWORD  written;
#else
        int     descriptors[2];
        ssize_t written;
#endif

#if defined(_WIN32)
        assert (CreatePipe (&readHandle, &writeHandle, NULL, 0));
        written = 0;
        assert (WriteFile (writeHandle, "x", 1, &written, NULL));
        source = c_source_new_readable (context, (intptr_t)readHandle, unexpected, &count);
#else
        assert (pipe (descriptors) == 0);
        written = write (descriptors[1], "x", 1);
        assert (written == 1);
        source = c_source_new_readable (context, descriptors[0], unexpected, &count);
#endif
        assert (source != NULL);
        assert (c_context_iteration (context, true));
        assert (count == 7);
        assert (c_source_destroy (source));
#if defined(_WIN32)
        writableHandle = CreateEventA (NULL, TRUE, TRUE, NULL);
        assert (writableHandle != NULL);
        source = c_source_new_writable (context, (intptr_t)writableHandle, unexpected, &count);
#else
        source = c_source_new_writable (context, descriptors[1], unexpected, &count);
#endif
        assert (source != NULL);
        assert (c_context_iteration (context, true));
        assert (count == 8);
        assert (c_source_destroy (source));
#if defined(_WIN32)
        CloseHandle (writableHandle);
        CloseHandle (readHandle);
        CloseHandle (writeHandle);
#else
        close (descriptors[0]);
        close (descriptors[1]);
#endif
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        CSourceFuncs funcs = {funcs_prepare_ready, NULL, funcs_dispatch_once, NULL};
        int          funcsCount = 0;
        uint32_t     funcsSourceId;

        source = c_source_new (context, &funcs, &funcsCount);
        assert (source != NULL);
        funcsSourceId = c_source_get_id (source);
        assert (c_context_find_source_by_id (context, funcsSourceId) == source);
        assert (c_context_find_source_by_user_data (context, &funcsCount) == source);
        assert (c_context_find_source_by_funcs_user_data (context, &funcs, &funcsCount) == source);
        assert (c_context_iteration (context, false));
        assert (funcsCount == 1);
        assert (c_source_remove (funcsSourceId));
        source = c_source_new (context, &funcs, &funcsCount);
        assert (source != NULL);
        assert (c_source_remove_by_user_data (&funcsCount));
        errno = 0;
        assert (!c_source_remove_by_user_data (&funcsCount) && errno == ENOENT);
        source = c_source_new (context, &funcs, &funcsCount);
        assert (source != NULL);
        assert (c_source_remove_by_funcs_user_data (&funcs, &funcsCount));
        errno = 0;
        assert (!c_source_remove_by_funcs_user_data (&funcs, &funcsCount) && errno == ENOENT);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        CurrentSourceState state = {NULL, 0};
        const char*        sourceName;

        source = c_source_new_idle (context, inspect_current_source, &state);
        assert (source != NULL);
        state.source = source;
        assert (c_source_ref (source) == source);
        c_source_unref (source);
        assert (!c_source_is_destroyed (source));
        assert (c_source_set_name (source, "inspect-current"));
        assert (c_source_get_name (source, &sourceName) && sourceName != NULL &&
                strcmp (sourceName, "inspect-current") == 0);
        assert (c_source_set_name_by_id (c_source_get_id (source), "inspect-by-id"));
        assert (c_source_get_name (source, &sourceName) && sourceName != NULL &&
                strcmp (sourceName, "inspect-by-id") == 0);
        errno = 0;
        assert (!c_source_set_name_by_id (c_source_get_id (source) + 1000, "missing") && errno == ENOENT);
        assert (c_source_get_current () == NULL);
        assert (c_context_depth () == 0);
        assert (c_context_iteration (context, false));
        assert (state.observed == 1);
        assert (c_source_is_destroyed (source));
        assert (c_source_ref (source) == source);
        assert (c_source_destroy (source));
        assert (c_source_is_destroyed (source));
        c_source_unref (source);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        CSourceFuncs funcs = {funcs_prepare_wait, NULL, funcs_dispatch_once, NULL};
        int          dispatchCount = 0;
        int64_t      readyTimeUs = 0;
        int64_t      readyTimeNs = 0;
        bool         ready = true;

        source = c_source_new (context, &funcs, &dispatchCount);
        assert (source != NULL);
        assert (c_source_set_ready_time (source, 12345));
        assert (c_source_get_ready_time (source, &readyTimeUs) && readyTimeUs == 12345);
        assert (c_source_clear_ready_time (source));
        assert (c_source_get_ready_time (source, &readyTimeUs) && readyTimeUs == -1);
        assert (c_source_get_ready_time_ns (source, &readyTimeNs) && readyTimeNs == -1);
        assert (c_source_prepare (source, &readyTimeUs, &ready) && !ready && readyTimeUs == 1000000);
        assert (c_source_destroy (source));
    }
    assert (c_context_free (context));

    {
        int      timeoutCount = 0;
        int      timeoutFullCount = 0;
        int      timeoutSecondsCount = 0;
        int      timeoutNsCount = 0;
        uint32_t timeoutId;
        uint32_t timeoutFullId;
        uint32_t timeoutSecondsId;

        source = c_source_new_timeout_ns (c_context_default (), 0, stop_signal, &timeoutNsCount);
        assert (source != NULL);
        assert (c_context_iteration (c_context_default (), true));
        assert (timeoutNsCount == 1);
        assert (c_source_destroy (source));
        context = c_context_new ();
        assert (context != NULL);
        assert (c_context_push_thread_default (context));
        source = c_source_new_timeout_ns_default (0, stop_signal, &timeoutNsCount);
        assert (source != NULL);
        assert (c_context_iteration (context, true));
        assert (timeoutNsCount == 2);
        assert (c_source_destroy (source));
        assert (c_context_pop_thread_default (context));
        assert (c_context_free (context));
        timeoutId = c_timeout_add_once (0, request_repeat, &timeoutCount);
        timeoutFullId = c_timeout_add_seconds_full (-5, 0, stop_signal, &timeoutFullCount, NULL, NULL);
        timeoutSecondsId = c_timeout_add_seconds_once (0, request_repeat, &timeoutSecondsCount);
        assert (timeoutId != 0);
        assert (timeoutFullId != 0);
        assert (timeoutSecondsId != 0);
        assert (c_context_iteration (c_context_default (), true));
        assert (c_context_iteration (c_context_default (), true));
        assert (c_context_iteration (c_context_default (), true));
        assert (timeoutCount == 1);
        assert (timeoutFullCount == 1);
        assert (timeoutSecondsCount == 1);
        errno = 0;
        assert (!c_source_remove (timeoutId) && errno == ENOENT);
        errno = 0;
        assert (!c_source_remove (timeoutFullId) && errno == ENOENT);
        errno = 0;
        assert (!c_source_remove (timeoutSecondsId) && errno == ENOENT);
    }

    context = c_context_new ();
    assert (context != NULL);
    source = c_source_new_custom (context, unexpected, NULL);
    assert (source != NULL);
    assert (c_source_get_time (source, &timeUs) && timeUs > 0);
    assert (c_source_get_time_ns (source, &timeNs) && timeNs >= (uint64_t)timeUs * 1000U);
    assert (c_source_destroy (source));
    assert (c_context_free (context));

    sourceId = c_idle_add (unexpected, &customCount);
    assert (sourceId != 0);
    assert (c_idle_remove_by_data (&customCount));
    errno = 0;
    assert (!c_source_remove (sourceId) && errno == ENOENT);

    context = c_context_new ();
    assert (context != NULL);
    {
        IndirectCallbackState state = {0, 0, 0, NULL};
        CSourceCallbackFuncs  funcs = {indirect_callback_ref, indirect_callback_unref, indirect_callback_get};

        source = c_source_new_custom (context, unexpected, NULL);
        assert (source != NULL);
        assert (c_source_set_callback_indirect (source, &state, &funcs));
        assert (state.refs == 0 && state.unrefs == 0);
        assert (c_source_trigger (source));
        assert (c_context_iteration (context, true));
        assert (state.value == 1 && state.observed == source);
        assert (c_source_destroy (source));
        assert (state.refs == 0 && state.unrefs == 1);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        uint32_t nativeSourceId;
        int      nativeCount = 0;

        source = c_idle_source_new ();
        assert (source != NULL);
        assert (c_source_set_callback (source, unexpected, &nativeCount, NULL));
        nativeSourceId = c_source_attach_to_context (source, context);
        assert (nativeSourceId != 0 && nativeSourceId == c_source_get_id (source));
        assert (c_source_get_context (source) == context);
        assert (c_context_iteration (context, true));
        assert (nativeCount == 1);
        c_source_unref (source);

        nativeCount = 0;
        source = c_timeout_source_new_ns (0);
        assert (source != NULL);
        assert (c_source_set_callback (source, unexpected, &nativeCount, NULL));
        nativeSourceId = c_source_attach_to_context (source, context);
        assert (nativeSourceId != 0 && nativeSourceId == c_source_get_id (source));
        assert (c_context_iteration (context, true));
        assert (nativeCount == 1);
        c_source_unref (source);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        CallbackSourceState        state = {0, 0, 0, 0};
        CSourceCallbackSourceFuncs funcs = {callback_source_prepare, NULL, callback_source_dispatch, NULL};

        source = c_source_new_callback (context, &funcs, &state, callback_source_destroy);
        assert (source != NULL);
        assert (c_source_set_callback (source, callback_source_run, &state, NULL));
        assert (c_context_iteration (context, true));
        assert (state.prepares > 0);
        assert (state.dispatches == 1);
        assert (state.callbacks == 1);
        assert (c_source_destroy (source));
        assert (state.destroyed == 1);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        CallbackSourceState        state = {0, 0, 0, 0};
        CSourceCallbackSourceFuncs funcs = {callback_source_prepare, NULL, callback_source_dispatch_allows_null, NULL};

        source = c_source_new_callback (context, &funcs, &state, NULL);
        assert (source != NULL);
        assert (c_context_iteration (context, true));
        assert (state.prepares > 0);
        assert (state.dispatches == 1);
        assert (state.callbacks == 0);
        assert (c_source_destroy (source));
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        NestedIterationState state = {context, 0, 0};

        source = c_idle_source_new ();
        assert (source != NULL);
        assert (c_source_set_callback (source, nested_iteration_callback, &state, NULL));
        assert (c_source_attach_to_context (source, context) != 0);
        assert (c_context_iteration (context, false));
        assert (state.dispatches == 1);
        assert (state.nestedIterations == 0);
        c_source_unref (source);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        NestedIterationState state = {context, 0, 0};

        source = c_idle_source_new ();
        assert (source != NULL);
        assert (c_source_set_callback (source, nested_iteration_callback, &state, NULL));
        assert (c_source_set_can_recurse (source, true));
        assert (c_source_attach_to_context (source, context) != 0);
        assert (c_context_iteration (context, false));
        assert (state.dispatches == 2);
        assert (state.nestedIterations == 1);
        c_source_unref (source);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        SourceOrder    order = {{0, 0}, 0};
        SourceOrderArg first = {&order, 1};
        SourceOrderArg second = {&order, 2};
        CSource*       firstSource;
        CSource*       secondSource;

        firstSource = c_source_new_idle (context, record_source_order, &first);
        assert (firstSource != NULL);
        secondSource = c_source_new_idle (context, record_source_order, &second);
        assert (secondSource != NULL);
        assert (c_context_iteration (context, false));
        assert (c_context_iteration (context, false));
        assert (order.count == 2 && order.values[0] == 1 && order.values[1] == 2);
        assert (c_source_destroy (firstSource));
        assert (c_source_destroy (secondSource));
    }
    {
        CSourceFuncs   funcs = {funcs_prepare_ready, NULL, record_extended_source_order, NULL};
        SourceOrder    order = {{0, 0}, 0};
        SourceOrderArg high = {&order, 1};
        SourceOrderArg low = {&order, 2};
        CSource*       highSource;
        CSource*       lowSource;
        int            priority;
        bool           ready;
        int64_t        timeoutUs;

        highSource = c_source_new (context, &funcs, &high);
        assert (highSource != NULL);
        assert (c_source_set_priority (highSource, -10));
        lowSource = c_source_new (context, &funcs, &low);
        assert (lowSource != NULL);
        assert (c_source_set_priority (lowSource, 10));
        assert (c_context_prepare (context, &priority, &ready, &timeoutUs));
        assert (ready && priority == -10);
        assert (c_context_iteration (context, false));
        assert (c_context_iteration (context, false));
        assert (order.count == 2 && order.values[0] == 1 && order.values[1] == 2);
        assert (c_source_destroy (highSource));
        assert (c_source_destroy (lowSource));
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    source = c_source_new_periodic (context, 1, repeat_three_times, &periodicCount);
    assert (source != NULL);
    assert (c_context_iteration (context, true));
    assert (c_context_iteration (context, true));
    assert (c_context_iteration (context, true));
    assert (periodicCount == 3);
    assert (c_source_destroy (source));
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        int nonReentrantState[2] = {0, 0};

        source = c_source_new_periodic (context, 1, non_reentrant_periodic, nonReentrantState);
        assert (source != NULL);
        assert (c_context_iteration (context, true));
        assert (c_context_iteration (context, true));
        assert (c_context_iteration (context, true));
        assert (nonReentrantState[0] == 3 && nonReentrantState[1] == 0);
        assert (c_source_destroy (source));
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        ConcurrentDestroy states[4];
        CThread*          workers[4];
        size_t            successCount = 0;
        size_t            index;

        source = c_source_new_idle (context, unexpected, &count);
        assert (source != NULL);
        for (index = 0; index < 4; ++index) {
            states[index].source = source;
            states[index].worker = NULL;
            states[index].destroyed = false;
            workers[index] = c_thread_new (destroy_source_worker, &states[index]);
            assert (workers[index] != NULL);
        }
        for (index = 0; index < 4; ++index) {
            assert (c_thread_join (workers[index]));
            assert (c_thread_free (workers[index]));
            if (states[index].destroyed)
                ++successCount;
        }
        assert (successCount == 1);
        assert (c_context_iteration (context, false));
        assert (count == 8);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        ConcurrentInvoke state = {context, 32, NULL, false};
        CThread*         worker;
        int              executed = 0;

        state.invoked = &executed;
        source = c_source_new_idle (context, unexpected, &count);
        assert (source != NULL);
        worker = c_thread_new (invoke_context_worker, &state);
        assert (worker != NULL);
        assert (c_source_destroy (source));
        assert (c_thread_join (worker));
        assert (!state.failed);
        assert (c_thread_free (worker));
        while (c_context_iteration (context, false)) {
        }
        assert (executed == state.taskCount);
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        ConcurrentDestroy state = {NULL, NULL, false};

        source = c_source_new_periodic (context, 5, destroy_periodic_from_worker, &state);
        assert (source != NULL);
        state.source = source;
        assert (c_context_iteration (context, true));
        assert (state.worker != NULL);
        assert (c_thread_join (state.worker));
        assert (state.destroyed);
        assert (c_thread_free (state.worker));
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    {
        int events[2] = {0, 0};

#if defined(_WIN32)
        source = c_source_new_signal (context, SIGINT, record_source_event, events);
#else
        source = c_source_new_signal (context, SIGUSR1, record_source_event, events);
#endif
        assert (source != NULL);
        errno = 0;
        assert (!c_source_set_priority (NULL, -10) && errno == EINVAL);
        assert (c_source_set_priority (source, -10));
#if defined(_WIN32)
        assert (raise (SIGINT) == 0);
#else
        assert (raise (SIGUSR1) == 0);
#endif
        wait_milliseconds (20);
        assert (c_context_pending (context));
        assert (c_context_invoke (context, record_context_event, events));
        assert (c_context_iteration (context, false));
        assert (events[0] == 1 && events[1] == 0);
        assert (c_context_iteration (context, false));
        assert (events[1] == 2);
        assert (c_source_destroy (source));
    }
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
    source = c_source_new_periodic (context, 1, unexpected, NULL);
    assert (source != NULL);
    for (unsigned int attempt = 0; attempt < 100 && !c_context_pending (context); ++attempt)
        wait_milliseconds (5);
    assert (c_context_pending (context));
    /* Destroy with a queued callback and no running event loop. */
    assert (c_source_destroy (source));
    assert (c_context_free (context));

    context = c_context_new ();
    assert (context != NULL);
#if defined(_WIN32)
    source = c_source_new_signal (context, SIGINT, stop_signal, &signalCount);
    assert (source != NULL);
    assert (raise (SIGINT) == 0);
#else
    source = c_source_new_signal (context, SIGUSR1, stop_signal, &signalCount);
    assert (source != NULL);
    assert (raise (SIGUSR1) == 0);
#endif
    assert (c_context_iteration (context, true));
    assert (signalCount == 1);
    assert (c_source_destroy (source));
    assert (c_context_free (context));

#if defined(_WIN32)
    {
        const char* executable = "cmd.exe";
        const char* arguments[] = {"cmd.exe", "/C", "exit", "9", NULL};

        process = c_process_spawn (executable, arguments, 4);
    }
#else
    {
        const char* executable = "/bin/sh";
        const char* arguments[] = {"sh", "-c", "exit 9", NULL};

        process = c_process_spawn (executable, arguments, 3);
    }
#endif
    assert (process != NULL);
    context = c_context_new ();
    assert (context != NULL);
    source = c_source_new_child (context, process, child_exit, &exitCode);
    assert (source != NULL);
    assert (c_context_iteration (context, true));
    assert (exitCode == 9);
    assert (c_source_destroy (source));
    assert (c_process_free (process));
    assert (c_context_free (context));

    return 0;
}
