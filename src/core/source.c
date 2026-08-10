#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX sleep declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "source.h"

#include "internal/portability/atomic.h"
#include "internal/portability/wait.h"
#include "once.h"
#include "thread.h"

#include <clib/memory.h>
#include <clib/string-util.h>
#include <clib/time.h>
#include <clib/tls.h>

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <poll.h>
#include <sys/wait.h>
#include <time.h>
#endif

#define C_SOURCE_SIGNAL_LIMIT 64
#define C_SOURCE_PRIORITY_BIAS UINT32_C (0x80000000)

static CInternalAtomicUint32  gsSignalPending[C_SOURCE_SIGNAL_LIMIT];
static CInternalAtomicPointer gsSignalOwners[C_SOURCE_SIGNAL_LIMIT];
static CInternalAtomicUint32  gsSourceNextId;
static COnce                  gsSourceRegistryOnce = C_ONCE_INIT;
static CInternalMutex         gsSourceRegistryMutex;
static bool                   gsSourceRegistryReady;
static CTlsKey                gsSourceDispatchStateKey = C_TLS_KEY_INVALID;
static COnce                  gsSourceDispatchStateOnce = C_ONCE_INIT;

typedef struct
{
    CSource*     current;
    unsigned int depth;
} CSourceDispatchState;

typedef struct _CSourceChildLink
{
    CSource*                  child;
    struct _CSourceChildLink* next;
} CSourceChildLink;

static uint32_t c_source_next_id (void)
{
    uint32_t id = c_internal_atomic_uint32_fetch_add (&gsSourceNextId, 1) + 1;
    if (id == 0)
        id = c_internal_atomic_uint32_fetch_add (&gsSourceNextId, 1) + 1;
    return id;
}

static void     c_source_release (CSource* source);
static uint32_t c_source_encode_priority (int priority);
static int      c_source_priority_value (const CSource* source);

static void c_source_dispatch_state_init (void* userData)
{
    (void)userData;
    (void)c_tls_key_new_full (&gsSourceDispatchStateKey, c_free);
}

static CSourceDispatchState* c_source_dispatch_state_get (void)
{
    CSourceDispatchState* state;

    c_once_call (&gsSourceDispatchStateOnce, c_source_dispatch_state_init, NULL);
    if (gsSourceDispatchStateKey == C_TLS_KEY_INVALID)
        return NULL;
    state = (CSourceDispatchState*)c_tls_get (gsSourceDispatchStateKey);
    if (state == NULL) {
        state = (CSourceDispatchState*)c_calloc (1, sizeof (*state));
        if (state == NULL)
            return NULL;
        if (!c_tls_set (gsSourceDispatchStateKey, state)) {
            c_free (state);
            return NULL;
        }
    }
    return state;
}

static CSourceDispatchState* c_source_dispatch_push (CSource* source, CSource** previous)
{
    CSourceDispatchState* state = c_source_dispatch_state_get ();

    if (previous != NULL)
        *previous = state == NULL ? NULL : state->current;
    if (state != NULL) {
        state->current = source;
        ++state->depth;
    }
    return state;
}

static void c_source_dispatch_pop (CSourceDispatchState* state, CSource* previous)
{
    if (state == NULL)
        return;
    if (state->depth > 0)
        --state->depth;
    state->current = previous;
}

static void c_source_signal_handler (int signalNumber)
{
    if (signalNumber > 0 && signalNumber < C_SOURCE_SIGNAL_LIMIT)
        c_internal_atomic_uint32_store (&gsSignalPending[signalNumber], 1);
}

typedef struct _CSourcePollEntry
{
    CPollFd*                  external;
    CPollFd                   fd;
    struct _CSourcePollEntry* next;
} CSourcePollEntry;

struct _CSource
{
    CContext*             context;
    uint32_t              id;
    CSourceFunc           func;
    void*                 userData;
    CInternalAtomicUint32 active;
    CInternalAtomicUint32 destroyed;
    CInternalAtomicUint32 refs;
    CInternalAtomicUint32 priority;
    char*                 name;
    CThread*              timerThread;
    uint32_t              timeoutMs;
    intptr_t              handle;
    bool                  readable;
    bool                  writable;
    bool                  child;
    bool                  signalSource;
    int                   signalNumber;
    void (*oldSignalHandler) (int);
    CProcess*                         process;
    CPid                              childPid;
    CChildSourceFunc                  childFunc;
    CChildWatchFunc                   childWatchFunc;
    bool                              childReady;
    int                               exitCode;
    bool                              periodic;
    CInternalMutex                    callbackMutex;
    CInternalCondition                callbackCondition;
    bool                              callbackDone;
    bool                              callbackInFlight;
    bool                              callbackRepeat;
    bool                              manual;
    bool                              once;
    bool                              canRecurse;
    bool                              customPoll;
    short                             pollEvents;
    CSourcePollEntry*                 pollEntries;
    CSourceChildLink*                 children;
    bool                              extended;
    const CSourceFuncs*               funcs;
    const CSourceCallbackSourceFuncs* callbackFuncs;
    CSourcePrepareFunc                prepare;
    CSourceCheckFunc                  check;
    CSourceDispatchFunc               dispatch;
    CSourceCallbackDispatchFunc       callbackDispatch;
    bool                              callbackAware;
    void*                             callbackData;
    CSourceDestroyNotify              callbackDestroyNotify;
    void*                             callbackDestroyData;
    CSourceDestroyNotify              destroyNotify;
    void*                             destroyData;
    CSourceDisposeFunc                dispose;
    void*                             disposeData;
    CInternalAtomicUint32             attached;
    CInternalAtomicUint32             dispatching;
    int64_t                           readyTimeUs;
    bool                              registered;
};

typedef struct _CSourceRegistryEntry
{
    CSource*                      source;
    struct _CSourceRegistryEntry* next;
} CSourceRegistryEntry;

typedef struct
{
    void*                       callbackData;
    const CSourceCallbackFuncs* callbackFuncs;
} CSourceIndirectCallback;

static CSourceRegistryEntry* gsSourceRegistry;

static void c_source_registry_init (void* userData)
{
    (void)userData;
    gsSourceRegistryReady = c_internal_mutex_init (&gsSourceRegistryMutex);
}

static CSource* c_source_registry_add (CSource* source)
{
    CSourceRegistryEntry* entry;

    c_once_call (&gsSourceRegistryOnce, c_source_registry_init, NULL);
    if (!gsSourceRegistryReady)
        return source;
    entry = (CSourceRegistryEntry*)c_malloc (sizeof (*entry));
    if (entry == NULL)
        return source;
    entry->source = source;
    c_internal_mutex_lock (&gsSourceRegistryMutex);
    (void)c_internal_atomic_uint32_fetch_add (&source->refs, 1);
    entry->next = gsSourceRegistry;
    gsSourceRegistry = entry;
    c_internal_mutex_unlock (&gsSourceRegistryMutex);
    return source;
}

static void c_source_registry_remove (CSource* source)
{
    CSourceRegistryEntry** cursor;
    CSourceRegistryEntry*  entry = NULL;

    if (!gsSourceRegistryReady)
        return;
    c_internal_mutex_lock (&gsSourceRegistryMutex);
    cursor = &gsSourceRegistry;
    while (*cursor != NULL && (*cursor)->source != source)
        cursor = &(*cursor)->next;
    if (*cursor != NULL) {
        entry = *cursor;
        *cursor = entry->next;
    }
    c_internal_mutex_unlock (&gsSourceRegistryMutex);
    if (entry != NULL) {
        c_free (entry);
        c_source_release (source);
    }
}

typedef bool (*CSourceRegistryPredicate) (const CSource* source, void* userData);

static CSource* c_source_registry_find (CContext* context, CSourceRegistryPredicate predicate, void* userData)
{
    CSourceRegistryEntry* entry;
    CSource*              result = NULL;

    c_once_call (&gsSourceRegistryOnce, c_source_registry_init, NULL);
    if (!gsSourceRegistryReady) {
        errno = ENOMEM;
        return NULL;
    }
    c_internal_mutex_lock (&gsSourceRegistryMutex);
    for (entry = gsSourceRegistry; entry != NULL; entry = entry->next) {
        if (entry->source->context == context && predicate (entry->source, userData)) {
            result = entry->source;
            break;
        }
    }
    c_internal_mutex_unlock (&gsSourceRegistryMutex);
    if (result == NULL)
        errno = ENOENT;
    return result;
}

static CSource* c_source_registry_find_global (CSourceRegistryPredicate predicate, void* userData)
{
    CSourceRegistryEntry* entry;
    CSource*              result = NULL;

    c_once_call (&gsSourceRegistryOnce, c_source_registry_init, NULL);
    if (!gsSourceRegistryReady) {
        errno = ENOMEM;
        return NULL;
    }
    c_internal_mutex_lock (&gsSourceRegistryMutex);
    for (entry = gsSourceRegistry; entry != NULL; entry = entry->next) {
        if (predicate (entry->source, userData)) {
            result = entry->source;
            (void)c_internal_atomic_uint32_fetch_add (&result->refs, 1);
            break;
        }
    }
    c_internal_mutex_unlock (&gsSourceRegistryMutex);
    if (result == NULL)
        errno = ENOENT;
    return result;
}

static bool c_source_registry_match_id (const CSource* source, void* userData)
{
    return source->id == *(const uint32_t*)userData;
}

static bool c_source_registry_match_user_data (const CSource* source, void* userData)
{
    return source->userData == userData;
}

typedef struct
{
    const CSourceFuncs* funcs;
    void*               userData;
} CSourceFuncsUserDataMatch;

static bool c_source_registry_match_funcs_user_data (const CSource* source, void* userData)
{
    const CSourceFuncsUserDataMatch* match = (const CSourceFuncsUserDataMatch*)userData;

    return source->funcs == match->funcs && source->userData == match->userData;
}

static bool c_source_indirect_dispatch (void* userData)
{
    CSourceIndirectCallback* indirect = (CSourceIndirectCallback*)userData;
    CSourceFunc              func = NULL;
    void*                    callbackUserData = NULL;

    if (!indirect->callbackFuncs->get (indirect->callbackData, c_source_get_current (), &func, &callbackUserData) ||
        func == NULL) {
        errno = EINVAL;
        return false;
    }
    return func (callbackUserData);
}

static void c_source_indirect_destroy (void* userData)
{
    CSourceIndirectCallback* indirect = (CSourceIndirectCallback*)userData;

    if (indirect->callbackFuncs->unref != NULL)
        indirect->callbackFuncs->unref (indirect->callbackData);
    c_free (indirect);
}

static void c_source_dispatch (void* userData);

static bool c_source_context_query (void* userData, int64_t* timeoutUs, bool* ready)
{
    CSource* source = (CSource*)userData;

    if (c_internal_atomic_uint32_load (&source->attached) == 0) {
        *ready = false;
        return true;
    }
    if (!source->canRecurse && c_internal_atomic_uint32_load (&source->dispatching) != 0) {
        *ready = false;
        return true;
    }
    return c_source_query (source, timeoutUs, ready);
}

static bool c_source_context_dispatch (void* userData)
{
    CSource*              source = (CSource*)userData;
    CSourceDispatchState* dispatchState;
    CSource*              previousSource = NULL;
    bool                  repeat;

    if (c_internal_atomic_uint32_load (&source->active) == 0)
        return false;
    (void)c_internal_atomic_uint32_fetch_add (&source->dispatching, 1);
    dispatchState = c_source_dispatch_push (source, &previousSource);
    repeat = source->dispatch (source, source->userData);
    c_source_dispatch_pop (dispatchState, previousSource);
    (void)c_internal_atomic_uint32_fetch_add (&source->dispatching, UINT32_MAX);
    if (!repeat)
        (void)c_internal_atomic_uint32_store (&source->attached, 0);
    return repeat;
}

static int c_source_context_poll_many (void* userData, CPollFd* fds, size_t capacity, size_t* required)
{
    CSource*          source = (CSource*)userData;
    CSourcePollEntry* entry;
    size_t            count = 0;

    if (source == NULL || required == NULL || (capacity != 0 && fds == NULL)) {
        errno = EINVAL;
        return -1;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        *required = 0;
        return 0;
    }
    for (entry = source->pollEntries; entry != NULL; entry = entry->next) {
        if (count < capacity) {
            fds[count] = entry->external != NULL ? *entry->external : entry->fd;
            fds[count].revents = 0;
        }
        ++count;
    }
    if (count == 0 && (source->customPoll || source->readable || source->writable)) {
        if (count < capacity) {
            fds[count].handle = source->handle;
            fds[count].events = source->customPoll
                                    ? source->pollEvents
                                    : (source->writable ? C_POLL_OUT : C_POLL_IN) | C_POLL_ERR | C_POLL_HUP;
            fds[count].revents = 0;
        }
        ++count;
    }
    *required = count;
    return 0;
}

static int c_source_context_priority (void* userData)
{
    return c_source_priority_value ((const CSource*)userData);
}

static bool c_source_native_idle_prepare (CSource* source, int64_t* timeoutUs, void* userData)
{
    (void)source;
    (void)userData;
    *timeoutUs = 0;
    return true;
}

static bool c_source_native_idle_check (CSource* source, void* userData)
{
    (void)source;
    (void)userData;
    return true;
}

static bool c_source_native_callback_dispatch (CSource* source, void* userData)
{
    (void)userData;
    if (source->func == NULL) {
        errno = EINVAL;
        return false;
    }
    return source->func (source->userData);
}

static bool c_source_native_timeout_prepare (CSource* source, int64_t* timeoutUs, void* userData)
{
    (void)userData;
    *timeoutUs = source->timeoutMs == 0 ? 0 : (int64_t)source->timeoutMs * 1000;
    return false;
}

static bool c_source_native_timeout_dispatch (CSource* source, void* userData)
{
    bool repeat;

    (void)userData;
    if (source->func == NULL) {
        errno = EINVAL;
        return false;
    }
    repeat = source->func (source->userData);
    if (repeat && source->timeoutMs != 0) {
        int64_t nowUs;

        if (c_time_monotonic_us (&nowUs) == 0)
            source->readyTimeUs = nowUs + (int64_t)source->timeoutMs * 1000;
    }
    return repeat;
}

static bool c_source_child_watch_poll (CSource* source, bool* ready)
{
    if (ready == NULL) {
        errno = EINVAL;
        return false;
    }
    if (source->childReady) {
        *ready = true;
        return true;
    }
#if defined(_WIN32)
    {
        DWORD status;
        DWORD waitResult = WaitForSingleObject ((HANDLE)(uintptr_t)source->childPid, 0);

        if (waitResult == WAIT_TIMEOUT) {
            *ready = false;
            return true;
        }
        if (waitResult != WAIT_OBJECT_0 || !GetExitCodeProcess ((HANDLE)(uintptr_t)source->childPid, &status)) {
            errno = EIO;
            return false;
        }
        source->exitCode = (int)status;
    }
#else
    {
        int   status;
        pid_t waitResult;

        do {
            waitResult = waitpid ((pid_t)source->childPid, &status, WNOHANG);
        } while (waitResult < 0 && errno == EINTR);
        if (waitResult == 0) {
            *ready = false;
            return true;
        }
        if (waitResult != (pid_t)source->childPid)
            return false;
        if (c_spawn_check_wait_status (status, &source->exitCode) != 0)
            return false;
    }
#endif
    source->childReady = true;
    *ready = true;
    return true;
}

static bool c_source_native_child_watch_prepare (CSource* source, int64_t* timeoutUs, void* userData)
{
    bool ready;

    (void)userData;
    if (timeoutUs == NULL) {
        errno = EINVAL;
        return false;
    }
    if (!c_source_child_watch_poll (source, &ready))
        return false;
    *timeoutUs = ready ? 0 : 10000;
    return ready;
}

static bool c_source_native_child_watch_check (CSource* source, void* userData)
{
    bool ready;

    (void)userData;
    return c_source_child_watch_poll (source, &ready) && ready;
}

static bool c_source_native_child_watch_dispatch (CSource* source, void* userData)
{
    (void)userData;
    if (source->func != NULL)
        ((CChildWatchFunc)(void (*) (void))source->func) (source->childPid, source->exitCode, source->userData);
    else if (source->childWatchFunc != NULL)
        source->childWatchFunc (source->childPid, source->exitCode, source->userData);
    else {
        errno = EINVAL;
        return false;
    }
    return false;
}

static CSource* c_source_new_unattached_extended (CSourcePrepareFunc prepare, CSourceCheckFunc check,
                                                  CSourceDispatchFunc dispatch)
{
    CSource* source;

    if (dispatch == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = c_calloc (1, sizeof (*source));
    if (source == NULL)
        return NULL;
    source->id = c_source_next_id ();
    source->manual = true;
    source->extended = true;
    source->prepare = prepare;
    source->check = check;
    source->dispatch = dispatch;
    source->readyTimeUs = -1;
    c_internal_atomic_uint32_init (&source->attached, 0);
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 1);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    return c_source_registry_add (source);
}

static void c_source_ref_callback (void* userData)
{
    CSource* source = (CSource*)userData;
    (void)c_internal_atomic_uint32_fetch_add (&source->refs, 1);
}

static void c_source_unref_callback (void* userData)
{
    c_source_release ((CSource*)userData);
}

static uint32_t c_source_encode_priority (int priority)
{
    return ((uint32_t)priority) ^ C_SOURCE_PRIORITY_BIAS;
}

static int c_source_decode_priority (uint32_t encoded)
{
    encoded ^= C_SOURCE_PRIORITY_BIAS;
    if (encoded <= (uint32_t)INT_MAX)
        return (int)encoded;
    return INT_MIN + (int)(encoded - (uint32_t)INT_MAX - 1);
}

static int c_source_priority_value (const CSource* source)
{
    return c_source_decode_priority (c_internal_atomic_uint32_load (&source->priority));
}

static bool c_source_ready_time_query (CSource* source, int64_t* timeoutUs, bool* ready)
{
    int64_t readyTimeUs;
    int64_t nowUs;
    int64_t remainingUs;

    c_internal_mutex_lock (&source->callbackMutex);
    readyTimeUs = source->readyTimeUs;
    c_internal_mutex_unlock (&source->callbackMutex);
    if (readyTimeUs < 0)
        return true;
    if (c_time_monotonic_us (&nowUs) != 0)
        return false;
    if (readyTimeUs <= nowUs) {
        *ready = true;
        *timeoutUs = 0;
        return true;
    }
    remainingUs = readyTimeUs - nowUs;
    if (*timeoutUs < 0 || remainingUs < *timeoutUs)
        *timeoutUs = remainingUs;
    return true;
}

static bool c_source_poll_query (CSource* source, bool* ready)
{
    CSourcePollEntry* entry;
    CPollFd*          descriptors;
    size_t            count = 0;
    size_t            index = 0;
    int               result;

    if (ready == NULL) {
        errno = EINVAL;
        return false;
    }
    *ready = false;
    for (entry = source->pollEntries; entry != NULL; entry = entry->next)
        ++count;
    if (count == 0)
        return true;
    descriptors = c_malloc_array (count, sizeof (*descriptors));
    if (descriptors == NULL)
        return false;
    for (entry = source->pollEntries; entry != NULL; entry = entry->next) {
        descriptors[index] = entry->external != NULL ? *entry->external : entry->fd;
        descriptors[index].revents = 0;
        ++index;
    }
    result = c_poll_wait (descriptors, count, 0);
    if (result < 0) {
        c_free (descriptors);
        return false;
    }
    index = 0;
    for (entry = source->pollEntries; entry != NULL; entry = entry->next) {
        if (entry->external != NULL)
            entry->external->revents = descriptors[index].revents;
        else
            entry->fd.revents = descriptors[index].revents;
        if (descriptors[index].revents != 0)
            *ready = true;
        ++index;
    }
    c_free (descriptors);
    return true;
}

static bool c_source_child_query (CSource* source, int64_t* timeoutUs, bool* ready)
{
    CSourceChildLink* link;

    if (ready == NULL || timeoutUs == NULL) {
        errno = EINVAL;
        return false;
    }
    for (link = source->children; link != NULL; link = link->next) {
        int64_t childTimeoutUs = -1;
        bool    childReady = false;

        if (c_internal_atomic_uint32_load (&link->child->active) == 0)
            continue;
        if (!link->child->extended)
            continue;
        if (!c_source_query (link->child, &childTimeoutUs, &childReady))
            continue;
        if (childReady)
            *ready = true;
        else if (childTimeoutUs >= 0 && (*timeoutUs < 0 || childTimeoutUs < *timeoutUs))
            *timeoutUs = childTimeoutUs;
    }
    return true;
}

static bool c_source_invoke (CSource* source)
{
    return c_context_invoke_priority (source->context, c_source_priority_value (source), c_source_dispatch, source);
}

static bool c_source_wakeup_context (CSource* source)
{
    return source->context == NULL || c_context_wakeup (source->context);
}

static void c_source_release (CSource* source)
{
    if (c_internal_atomic_uint32_fetch_add (&source->refs, UINT32_MAX) == 1) {
        while (source->pollEntries != NULL) {
            CSourcePollEntry* entry = source->pollEntries;

            source->pollEntries = entry->next;
            c_free (entry);
        }
        while (source->children != NULL) {
            CSourceChildLink* link = source->children;

            source->children = link->next;
            c_source_release (link->child);
            c_free (link);
        }
        if (source->funcs != NULL && source->funcs->finalize != NULL)
            source->funcs->finalize (source, source->userData);
        if (source->callbackFuncs != NULL && source->callbackFuncs->finalize != NULL)
            source->callbackFuncs->finalize (source, source->userData);
        if (source->callbackDestroyNotify != NULL)
            source->callbackDestroyNotify (source->callbackDestroyData);
        if (source->dispose != NULL)
            source->dispose (source, source->disposeData);
        if (source->destroyNotify != NULL)
            source->destroyNotify (source->destroyData);
        c_free (source->name);
        c_free (source);
    }
}

static void c_source_dispatch (void* userData)
{
    CSource*              source = (CSource*)userData;
    CSourceDispatchState* dispatchState;
    CSource*              previousSource = NULL;
    bool                  repeat;

    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        c_source_release (source);
        return;
    }
    dispatchState = c_source_dispatch_push (source, &previousSource);
    if (source->extended) {
        repeat = source->dispatch (source, source->userData);
    } else if (source->child) {
        if (source->childWatchFunc != NULL)
            source->childWatchFunc (source->childPid, source->exitCode, source->userData);
        else
            source->childFunc (source->exitCode, source->userData);
        repeat = false;
    } else if (source->periodic || source->signalSource) {
        repeat = source->func (source->userData);
        c_internal_mutex_lock (&source->callbackMutex);
        source->callbackRepeat = repeat;
        source->callbackDone = true;
        source->callbackInFlight = false;
        c_internal_condition_notify_all (&source->callbackCondition);
        c_internal_mutex_unlock (&source->callbackMutex);
        c_source_dispatch_pop (dispatchState, previousSource);
        c_source_release (source);
        return;
    } else {
        repeat = source->func (source->userData);
    }
    if (!source->manual && !source->once && !source->customPoll && repeat &&
        c_internal_atomic_uint32_load (&source->active) != 0 && c_source_invoke (source)) {
        c_source_dispatch_pop (dispatchState, previousSource);
        return;
    }
    if (!source->manual) {
        c_internal_atomic_uint32_store (&source->active, 0);
        c_source_registry_remove (source);
    }
    c_source_dispatch_pop (dispatchState, previousSource);
    c_source_release (source);
}

static void c_source_sleep (uint32_t timeoutMs)
{
#if defined(_WIN32)
    Sleep (timeoutMs);
#else
    struct timespec delay = {(time_t)(timeoutMs / 1000), (long)(timeoutMs % 1000) * 1000000L};

    (void)nanosleep (&delay, NULL);
#endif
}

static bool c_source_wait_io (CSource* source)
{
    if (source->customPoll) {
        CPollFd descriptor = {source->handle, source->pollEvents, 0};
        int     result;

        do {
            result = c_poll_wait (&descriptor, 1, 10);
        } while (result == 0 && c_internal_atomic_uint32_load (&source->active) != 0);
        return result > 0 && descriptor.revents != 0;
    }
#if defined(_WIN32)
    while (c_internal_atomic_uint32_load (&source->active) != 0) {
        if (WaitForSingleObject ((HANDLE)(uintptr_t)source->handle, 10) == WAIT_OBJECT_0)
            return true;
    }
    return false;
#else
    struct pollfd descriptor = {(int)source->handle, source->writable ? POLLOUT : POLLIN, 0};
    int           result;

    while (c_internal_atomic_uint32_load (&source->active) != 0) {
        do {
            result = poll (&descriptor, 1, 10);
        } while (result < 0 && errno == EINTR);
        if (result > 0 &&
            (descriptor.revents & (source->writable ? (POLLOUT | POLLERR) : (POLLIN | POLLHUP | POLLERR))) != 0)
            return true;
    }
    return false;
#endif
}

static bool c_source_wait_child (CSource* source)
{
    int result;

    if (source->process == NULL) {
#if defined(_WIN32)
        DWORD status;

        while (c_internal_atomic_uint32_load (&source->active) != 0) {
            DWORD waitResult = WaitForSingleObject ((HANDLE)(uintptr_t)source->childPid, 10);

            if (waitResult == WAIT_TIMEOUT)
                continue;
            if (waitResult != WAIT_OBJECT_0 || !GetExitCodeProcess ((HANDLE)(uintptr_t)source->childPid, &status)) {
                errno = EIO;
                return false;
            }
            source->exitCode = (int)status;
            return true;
        }
        return false;
#else
        while (c_internal_atomic_uint32_load (&source->active) != 0) {
            int   status;
            pid_t waitResult;

            do {
                waitResult = waitpid ((pid_t)source->childPid, &status, WNOHANG);
            } while (waitResult < 0 && errno == EINTR);
            if (waitResult == (pid_t)source->childPid) {
                return c_spawn_check_wait_status (status, &source->exitCode) == 0;
            }
            if (waitResult < 0)
                return false;
            c_source_sleep (10);
        }
        return false;
#endif
    }
    while (c_internal_atomic_uint32_load (&source->active) != 0) {
        errno = 0;
        result = c_process_wait_timeout (source->process, 10, &source->exitCode);
        if (result == 0) {
            return true;
        }
        if (errno != ETIMEDOUT) {
            return false;
        }
    }
    return false;
}

static void c_source_timer_thread (void* userData)
{
    CSource* source = (CSource*)userData;

    if (source->child) {
        if (!c_source_wait_child (source)) {
            c_source_release (source);
            return;
        }
    } else if (source->readable || source->writable) {
        if (!c_source_wait_io (source)) {
            c_source_release (source);
            return;
        }
    } else {
        c_source_sleep (source->timeoutMs);
    }
    if (c_internal_atomic_uint32_load (&source->active) != 0) {
        (void)c_internal_atomic_uint32_fetch_add (&source->refs, 1);
        if (!c_source_invoke (source)) {
            c_source_release (source);
        }
    }
    c_source_release (source);
}

static void c_source_periodic_thread (void* userData)
{
    CSource* source = (CSource*)userData;
    bool     repeat = true;

    while (repeat && c_internal_atomic_uint32_load (&source->active) != 0) {
        c_source_sleep (source->timeoutMs);
        if (c_internal_atomic_uint32_load (&source->active) == 0) {
            break;
        }
        (void)c_internal_atomic_uint32_fetch_add (&source->refs, 1);
        c_internal_mutex_lock (&source->callbackMutex);
        source->callbackDone = false;
        source->callbackInFlight = true;
        c_internal_mutex_unlock (&source->callbackMutex);
        if (!c_source_invoke (source)) {
            c_internal_mutex_lock (&source->callbackMutex);
            source->callbackInFlight = false;
            c_internal_condition_notify_all (&source->callbackCondition);
            c_internal_mutex_unlock (&source->callbackMutex);
            c_source_release (source);
            break;
        }
        c_internal_mutex_lock (&source->callbackMutex);
        while (!source->callbackDone && c_internal_atomic_uint32_load (&source->active) != 0)
            c_internal_condition_wait (&source->callbackCondition, &source->callbackMutex);
        repeat = source->callbackRepeat;
        c_internal_mutex_unlock (&source->callbackMutex);
    }
    c_source_release (source);
}

static bool c_source_wait_signal (CSource* source)
{
    while (c_internal_atomic_uint32_load (&source->active) != 0) {
        if (c_internal_atomic_uint32_load (&gsSignalPending[source->signalNumber]) != 0) {
            c_internal_atomic_uint32_store (&gsSignalPending[source->signalNumber], 0);
            return true;
        }
        c_source_sleep (1);
    }
    return false;
}

static void c_source_signal_thread (void* userData)
{
    CSource* source = (CSource*)userData;
    bool     repeat = true;

    while (repeat && c_internal_atomic_uint32_load (&source->active) != 0) {
        if (!c_source_wait_signal (source))
            break;
        (void)c_internal_atomic_uint32_fetch_add (&source->refs, 1);
        c_internal_mutex_lock (&source->callbackMutex);
        source->callbackDone = false;
        source->callbackInFlight = true;
        c_internal_mutex_unlock (&source->callbackMutex);
        if (!c_source_invoke (source)) {
            c_internal_mutex_lock (&source->callbackMutex);
            source->callbackInFlight = false;
            c_internal_condition_notify_all (&source->callbackCondition);
            c_internal_mutex_unlock (&source->callbackMutex);
            c_source_release (source);
            break;
        }
        c_internal_mutex_lock (&source->callbackMutex);
        while (!source->callbackDone && c_internal_atomic_uint32_load (&source->active) != 0)
            c_internal_condition_wait (&source->callbackCondition, &source->callbackMutex);
        repeat = source->callbackRepeat;
        c_internal_mutex_unlock (&source->callbackMutex);
    }
    c_source_release (source);
}

CSource* c_source_new_idle (CContext* context, CSourceFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->func = func;
    source->userData = userData;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = NULL;
    source->timeoutMs = 0;
    source->handle = 0;
    source->readable = false;
    source->writable = false;
    source->child = false;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childFunc = NULL;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = false;
    source->customPoll = false;
    source->pollEvents = 0;
    if (!c_source_invoke (source)) {
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_source_new_idle_default (CSourceFunc func, void* userData)
{
    return c_source_new_idle (c_context_get_thread_default (), func, userData);
}

CSource* c_source_new_idle_once (CContext* context, CSourceFunc func, void* userData)
{
    CSource* source = c_source_new_idle (context, func, userData);

    if (source == NULL)
        return NULL;
    source->once = true;
    return source;
}

CSource* c_source_new_idle_once_default (CSourceFunc func, void* userData)
{
    return c_source_new_idle_once (c_context_get_thread_default (), func, userData);
}

CSource* c_idle_source_new (void)
{
    CSource* source = c_source_new_unattached_extended (c_source_native_idle_prepare, c_source_native_idle_check,
                                                        c_source_native_callback_dispatch);

    if (source != NULL)
        (void)c_source_set_priority (source, 200);
    return source;
}

static uint32_t c_source_add_take (CSource* source)
{
    uint32_t id;

    if (source == NULL)
        return 0;
    id = c_source_get_id (source);
    c_source_release (source);
    return id;
}

uint32_t c_idle_add (CSourceFunc func, void* userData)
{
    return c_source_add_take (c_source_new_idle (c_context_default (), func, userData));
}

uint32_t c_idle_add_once (CSourceFunc func, void* userData)
{
    return c_source_add_take (c_source_new_idle_once (c_context_default (), func, userData));
}

uint32_t c_idle_add_full (int priority, CSourceFunc func, void* userData, CSourceDestroyNotify destroyNotify,
                          void* destroyData)
{
    CSource* source = c_source_new_idle (c_context_default (), func, userData);

    if (source == NULL)
        return 0;
    source->destroyNotify = destroyNotify;
    source->destroyData = destroyData;
    if (!c_source_set_priority (source, priority)) {
        c_source_destroy (source);
        return 0;
    }
    return c_source_add_take (source);
}

CSource* c_source_new_custom (CContext* context, CSourceFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->func = func;
    source->userData = userData;
    source->timeoutMs = 0;
    source->handle = 0;
    source->readable = false;
    source->writable = false;
    source->child = false;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childFunc = NULL;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = true;
    source->customPoll = false;
    source->pollEvents = 0;
    source->timerThread = NULL;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 1);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    return c_source_registry_add (source);
}

CSource* c_source_new_extended (CContext* context, CSourcePrepareFunc prepare, CSourceCheckFunc check,
                                CSourceDispatchFunc dispatch, void* userData)
{
    return c_source_new_extended_full (context, prepare, check, dispatch, userData, NULL);
}

CSource* c_source_new_extended_full (CContext* context, CSourcePrepareFunc prepare, CSourceCheckFunc check,
                                     CSourceDispatchFunc dispatch, void* userData, CSourceDestroyNotify destroyNotify)
{
    CSource* source;

    if (context == NULL || dispatch == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = c_calloc (1, sizeof (*source));
    if (source == NULL)
        return NULL;
    memset (source, 0, sizeof (*source));
    source->context = context;
    source->id = c_source_next_id ();
    source->userData = userData;
    source->manual = true;
    source->extended = true;
    source->prepare = prepare;
    source->check = check;
    source->dispatch = dispatch;
    source->destroyNotify = destroyNotify;
    source->destroyData = userData;
    c_internal_atomic_uint32_init (&source->attached, 1);
    source->readyTimeUs = -1;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 1);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    if (!c_context_source_register_full_many_priority (
            context, source, c_source_context_query, c_source_context_dispatch, c_source_context_poll_many,
            c_source_context_priority, c_source_ref_callback, c_source_unref_callback)) {
        c_source_release (source);
        return NULL;
    }
    source->registered = true;
    return c_source_registry_add (source);
}

static bool c_source_callback_aware_dispatch (CSource* source, void* userData)
{
    if (source->callbackDispatch == NULL) {
        errno = EINVAL;
        return false;
    }
    return source->callbackDispatch (source, source->func, source->callbackData, userData);
}

CSource* c_source_new_callback (CContext* context, const CSourceCallbackSourceFuncs* funcs, void* userData,
                                CSourceDestroyNotify destroyNotify)
{
    CSource* source;

    if (funcs == NULL || funcs->dispatch == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = c_source_new_extended_full (context, funcs->prepare, funcs->check, c_source_callback_aware_dispatch,
                                         userData, destroyNotify);
    if (source == NULL)
        return NULL;
    source->callbackAware = true;
    source->callbackFuncs = funcs;
    source->callbackDispatch = funcs->dispatch;
    return source;
}

CSource* c_source_new (CContext* context, const CSourceFuncs* funcs, void* userData)
{
    CSource* source;

    if (funcs == NULL || funcs->dispatch == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = c_source_new_extended_full (context, funcs->prepare, funcs->check, funcs->dispatch, userData, NULL);
    if (source == NULL)
        return NULL;
    source->funcs = funcs;
    return source;
}

bool c_source_set_funcs (CSource* source, const CSourceFuncs* funcs)
{
    if (source == NULL || funcs == NULL || funcs->dispatch == NULL) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    source->funcs = funcs;
    source->prepare = funcs->prepare;
    source->check = funcs->check;
    source->dispatch = funcs->dispatch;
    source->extended = true;
    return c_source_wakeup_context (source);
}

bool c_source_set_callback (CSource* source, CSourceFunc func, void* userData, CSourceDestroyNotify destroyNotify)
{
    if (source == NULL || func == NULL) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    if (source->callbackAware) {
        if (source->callbackDestroyNotify != NULL && source->callbackData != userData)
            source->callbackDestroyNotify (source->callbackDestroyData);
        source->func = func;
        source->callbackData = userData;
        source->callbackDestroyNotify = destroyNotify;
        source->callbackDestroyData = userData;
        return true;
    }
    if (source->destroyNotify != NULL && source->userData != userData)
        source->destroyNotify (source->destroyData);
    source->func = func;
    source->userData = userData;
    source->destroyNotify = destroyNotify;
    source->destroyData = userData;
    return true;
}

bool c_source_set_callback_indirect (CSource* source, void* callbackData, const CSourceCallbackFuncs* callbackFuncs)
{
    CSourceIndirectCallback* indirect;

    if (source == NULL || callbackData == NULL || callbackFuncs == NULL || callbackFuncs->get == NULL) {
        errno = EINVAL;
        return false;
    }
    indirect = (CSourceIndirectCallback*)c_malloc (sizeof (*indirect));
    if (indirect == NULL)
        return false;
    indirect->callbackData = callbackData;
    indirect->callbackFuncs = callbackFuncs;
    if (!c_source_set_callback (source, c_source_indirect_dispatch, indirect, c_source_indirect_destroy)) {
        c_free (indirect);
        return false;
    }
    return true;
}

bool c_source_prepare (CSource* source, int64_t* timeoutUs, bool* ready)
{
    if (source == NULL || !source->extended || timeoutUs == NULL || ready == NULL) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    *ready = source->prepare == NULL ? false : source->prepare (source, timeoutUs, source->userData);
    return c_source_ready_time_query (source, timeoutUs, ready);
}

bool c_source_query (CSource* source, int64_t* timeoutUs, bool* ready)
{
    if (source == NULL || !source->extended || timeoutUs == NULL || ready == NULL) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    *ready = source->prepare == NULL ? false : source->prepare (source, timeoutUs, source->userData);
    if (!*ready && source->check != NULL)
        *ready = source->check (source, source->userData);
    if (!*ready && !c_source_poll_query (source, ready))
        return false;
    if (!*ready && !c_source_child_query (source, timeoutUs, ready))
        return false;
    return c_source_ready_time_query (source, timeoutUs, ready);
}

bool c_source_check (CSource* source, bool* ready)
{
    if (source == NULL || !source->extended || ready == NULL) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    *ready = source->check == NULL ? false : source->check (source, source->userData);
    if (!*ready && !c_source_poll_query (source, ready))
        return false;
    return true;
}

bool c_source_attach (CSource* source)
{
    if (source == NULL || !source->extended) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    {
        uint32_t expected = 0;
        if (c_internal_atomic_uint32_compare_exchange (&source->attached, &expected, 1))
            return true;
        (void)expected;
        errno = EALREADY;
        return false;
    }
}

uint32_t c_source_attach_to_context (CSource* source, CContext* context)
{
    CContext* target;
    uint32_t  expected;

    if (source == NULL || !source->extended) {
        errno = EINVAL;
        return 0;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return 0;
    }
    target = context != NULL ? context : c_context_default ();
    if (target == NULL) {
        errno = EINVAL;
        return 0;
    }
    if (source->context != NULL && source->context != target) {
        errno = EALREADY;
        return 0;
    }
    expected = 0;
    if (!c_internal_atomic_uint32_compare_exchange (&source->attached, &expected, 1)) {
        errno = EALREADY;
        return 0;
    }
    if (!source->registered) {
        source->context = target;
        if (!c_context_source_register_full_many_priority (
                target, source, c_source_context_query, c_source_context_dispatch, c_source_context_poll_many,
                c_source_context_priority, c_source_ref_callback, c_source_unref_callback)) {
            c_internal_atomic_uint32_store (&source->attached, 0);
            source->context = NULL;
            return 0;
        }
        source->registered = true;
    } else {
        (void)c_context_wakeup (target);
    }
    return source->id;
}

bool c_source_detach (CSource* source)
{
    if (source == NULL || !source->extended) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    {
        uint32_t expected = 1;
        if (!c_internal_atomic_uint32_compare_exchange (&source->attached, &expected, 0)) {
            errno = EALREADY;
            return false;
        }
    }
    return true;
}

CContext* c_source_get_context (const CSource* source)
{
    if (source == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return source->context;
}

CContext* c_source_dup_context (const CSource* source)
{
    if (source == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_context_ref (source->context);
}

bool c_source_is_attached (const CSource* source)
{
    if (source == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_internal_atomic_uint32_load (&source->attached) != 0 &&
           c_internal_atomic_uint32_load (&source->active) != 0;
}

bool c_source_set_ready_time (CSource* source, int64_t readyTimeUs)
{
    if (source == NULL || !source->extended) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    c_internal_mutex_lock (&source->callbackMutex);
    source->readyTimeUs = readyTimeUs;
    c_internal_mutex_unlock (&source->callbackMutex);
    return c_source_wakeup_context (source);
}

bool c_source_get_ready_time (const CSource* source, int64_t* readyTimeUs)
{
    if (source == NULL || !source->extended || readyTimeUs == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock ((CInternalMutex*)&source->callbackMutex);
    *readyTimeUs = source->readyTimeUs;
    c_internal_mutex_unlock ((CInternalMutex*)&source->callbackMutex);
    return true;
}

bool c_source_set_ready_time_ns (CSource* source, int64_t readyTimeNs)
{
    if (readyTimeNs < 0)
        return c_source_set_ready_time (source, -1);
    return c_source_set_ready_time (source, readyTimeNs / 1000);
}

bool c_source_get_ready_time_ns (const CSource* source, int64_t* readyTimeNs)
{
    int64_t readyTimeUs;

    if (readyTimeNs == NULL) {
        errno = EINVAL;
        return false;
    }
    if (!c_source_get_ready_time (source, &readyTimeUs))
        return false;
    if (readyTimeUs < 0) {
        *readyTimeNs = readyTimeUs;
        return true;
    }
    if (readyTimeUs > INT64_MAX / 1000) {
        errno = EOVERFLOW;
        return false;
    }
    *readyTimeNs = readyTimeUs * 1000;
    return true;
}

bool c_source_clear_ready_time (CSource* source)
{
    return c_source_set_ready_time (source, -1);
}

bool c_source_set_can_recurse (CSource* source, bool canRecurse)
{
    if (source == NULL) {
        errno = EINVAL;
        return false;
    }
    source->canRecurse = canRecurse;
    return true;
}

bool c_source_get_can_recurse (const CSource* source)
{
    if (source == NULL) {
        errno = EINVAL;
        return false;
    }
    return source->canRecurse;
}

bool c_source_get_poll_fd (const CSource* source, CPollFd* pollFd)
{
    if (source == NULL || pollFd == NULL) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    if (source->pollEntries != NULL) {
        *pollFd = source->pollEntries->external != NULL ? *source->pollEntries->external : source->pollEntries->fd;
        pollFd->revents = 0;
        return true;
    }
    if (!source->customPoll && !source->readable && !source->writable) {
        errno = ENOTSUP;
        return false;
    }
    pollFd->handle = source->handle;
    pollFd->events =
        source->customPoll ? source->pollEvents : (source->writable ? C_POLL_OUT : C_POLL_IN) | C_POLL_ERR | C_POLL_HUP;
    pollFd->revents = 0;
    return true;
}

bool c_source_add_poll (CSource* source, CPollFd* pollFd)
{
    CSourcePollEntry*  entry;
    CSourcePollEntry** cursor;

    if (source == NULL || pollFd == NULL || pollFd->handle < 0 || pollFd->events == 0) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    if (source->customPoll || source->readable || source->writable) {
        errno = EBUSY;
        return false;
    }
    for (entry = source->pollEntries; entry != NULL; entry = entry->next) {
        if (entry->external == pollFd) {
            errno = EALREADY;
            return false;
        }
    }
    entry = c_malloc (sizeof (*entry));
    if (entry == NULL)
        return false;
    pollFd->revents = 0;
    entry->external = pollFd;
    entry->fd = *pollFd;
    entry->next = NULL;
    cursor = &source->pollEntries;
    while (*cursor != NULL)
        cursor = &(*cursor)->next;
    *cursor = entry;
    return c_source_wakeup_context (source);
}

bool c_source_remove_poll (CSource* source, CPollFd* pollFd)
{
    CSourcePollEntry** cursor;
    CSourcePollEntry*  entry;

    if (source == NULL || pollFd == NULL) {
        errno = EINVAL;
        return false;
    }
    cursor = &source->pollEntries;
    while (*cursor != NULL && (*cursor)->external != pollFd)
        cursor = &(*cursor)->next;
    if (*cursor == NULL) {
        errno = ENOENT;
        return false;
    }
    entry = *cursor;
    *cursor = entry->next;
    pollFd->revents = 0;
    c_free (entry);
    return c_source_wakeup_context (source);
}

CSourcePollTag c_source_add_unix_fd (CSource* source, int fd, short events)
{
    CSourcePollEntry*  entry;
    CSourcePollEntry** cursor;

    if (source == NULL || fd < 0 || events == 0) {
        errno = EINVAL;
        return NULL;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return NULL;
    }
    if (source->customPoll || source->readable || source->writable) {
        errno = EBUSY;
        return NULL;
    }
    entry = c_malloc (sizeof (*entry));
    if (entry == NULL)
        return NULL;
    entry->external = NULL;
    entry->fd.handle = (intptr_t)fd;
    entry->fd.events = events;
    entry->fd.revents = 0;
    entry->next = NULL;
    cursor = &source->pollEntries;
    while (*cursor != NULL)
        cursor = &(*cursor)->next;
    *cursor = entry;
    (void)c_source_wakeup_context (source);
    return (CSourcePollTag)entry;
}

void c_source_modify_unix_fd (CSource* source, CSourcePollTag tag, short events)
{
    CSourcePollEntry* entry;
    CSourcePollEntry* cursor;

    if (source == NULL || tag == NULL || events == 0)
        return;
    for (cursor = source->pollEntries; cursor != NULL && cursor != (CSourcePollEntry*)tag; cursor = cursor->next) {
    }
    if (cursor == NULL)
        return;
    entry = cursor;
    if (entry->external != NULL)
        return;
    entry->fd.events = events;
    entry->fd.revents = 0;
    (void)c_source_wakeup_context (source);
}

bool c_source_query_unix_fd (CSource* source, CSourcePollTag tag, short* revents)
{
    CSourcePollEntry* entry;
    CSourcePollEntry* cursor;
    bool              ready = false;

    if (source == NULL || tag == NULL || revents == NULL) {
        errno = EINVAL;
        return false;
    }
    for (cursor = source->pollEntries; cursor != NULL && cursor != (CSourcePollEntry*)tag; cursor = cursor->next) {
    }
    if (cursor == NULL) {
        errno = EINVAL;
        return false;
    }
    entry = cursor;
    if (entry->external != NULL) {
        errno = EINVAL;
        return false;
    }
    if (!c_source_poll_query (source, &ready))
        return false;
    *revents = entry->fd.revents;
    return true;
}

void c_source_remove_unix_fd (CSource* source, CSourcePollTag tag)
{
    CSourcePollEntry*  entry;
    CSourcePollEntry** cursor;

    if (source == NULL || tag == NULL)
        return;
    cursor = &source->pollEntries;
    while (*cursor != NULL && *cursor != (CSourcePollEntry*)tag)
        cursor = &(*cursor)->next;
    if (*cursor == NULL)
        return;
    entry = *cursor;
    if (entry->external != NULL)
        return;
    *cursor = entry->next;
    c_free (entry);
    (void)c_source_wakeup_context (source);
}

bool c_source_add_child_source (CSource* source, CSource* child)
{
    CSourceChildLink* link;

    if (source == NULL || child == NULL || source == child || source->context != child->context) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0 || c_internal_atomic_uint32_load (&child->active) == 0) {
        errno = EPIPE;
        return false;
    }
    for (link = source->children; link != NULL; link = link->next) {
        if (link->child == child) {
            errno = EALREADY;
            return false;
        }
    }
    link = c_malloc (sizeof (*link));
    if (link == NULL)
        return false;
    link->child = c_source_ref (child);
    link->next = source->children;
    source->children = link;
    return c_context_wakeup (source->context);
}

bool c_source_remove_child_source (CSource* source, CSource* child)
{
    CSourceChildLink** cursor;
    CSourceChildLink*  link;

    if (source == NULL || child == NULL) {
        errno = EINVAL;
        return false;
    }
    cursor = &source->children;
    while (*cursor != NULL && (*cursor)->child != child)
        cursor = &(*cursor)->next;
    if (*cursor == NULL) {
        errno = ENOENT;
        return false;
    }
    link = *cursor;
    *cursor = link->next;
    c_source_release (link->child);
    c_free (link);
    return c_context_wakeup (source->context);
}

CSource* c_source_new_poll (CContext* context, intptr_t handle, short events, CSourceFunc func, void* userData)
{
    CSource* source;
    short    allowedEvents = C_POLL_IN | C_POLL_OUT | C_POLL_ERR | C_POLL_HUP;

    if (context == NULL || func == NULL || handle < 0 || events == 0 || (events & (short)~allowedEvents) != 0) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->func = func;
    source->userData = userData;
    source->timeoutMs = 0;
    source->handle = handle;
    source->readable = true;
    source->writable = false;
    source->child = false;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childFunc = NULL;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = false;
    source->customPoll = true;
    source->pollEvents = events;
    source->timerThread = NULL;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = c_thread_new (c_source_timer_thread, source);
    if (source->timerThread == NULL) {
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_source_new_poll_default (intptr_t handle, short events, CSourceFunc func, void* userData)
{
    return c_source_new_poll (c_context_get_thread_default (), handle, events, func, userData);
}

bool c_source_trigger (CSource* source)
{
    if (source == NULL || !source->manual) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        errno = EPIPE;
        return false;
    }
    if (source->extended && c_internal_atomic_uint32_load (&source->attached) == 0) {
        errno = EPIPE;
        return false;
    }
    (void)c_internal_atomic_uint32_fetch_add (&source->refs, 1);
    if (!c_source_invoke (source)) {
        c_source_release (source);
        return false;
    }
    return true;
}

CSource* c_source_new_timeout (CContext* context, uint32_t timeoutMs, CSourceFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->func = func;
    source->userData = userData;
    source->timeoutMs = timeoutMs;
    source->timerThread = NULL;
    source->handle = 0;
    source->readable = false;
    source->writable = false;
    source->child = false;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childFunc = NULL;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = false;
    source->customPoll = false;
    source->pollEvents = 0;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = c_thread_new (c_source_timer_thread, source);
    if (source->timerThread == NULL) {
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_source_new_timeout_default (uint32_t timeoutMs, CSourceFunc func, void* userData)
{
    return c_source_new_timeout (c_context_get_thread_default (), timeoutMs, func, userData);
}

CSource* c_source_new_timeout_ns (CContext* context, uint64_t timeoutNs, CSourceFunc func, void* userData)
{
    uint64_t timeoutMs;

    if (timeoutNs > (uint64_t)UINT32_MAX * 1000000U) {
        errno = EOVERFLOW;
        return NULL;
    }
    timeoutMs = timeoutNs / 1000000U;
    if (timeoutNs != 0 && timeoutNs % 1000000U != 0)
        ++timeoutMs;
    return c_source_new_timeout (context, (uint32_t)timeoutMs, func, userData);
}

CSource* c_source_new_timeout_ns_default (uint64_t timeoutNs, CSourceFunc func, void* userData)
{
    return c_source_new_timeout_ns (c_context_get_thread_default (), timeoutNs, func, userData);
}

CSource* c_source_new_timeout_seconds (CContext* context, uint32_t timeoutSeconds, CSourceFunc func, void* userData)
{
    if (timeoutSeconds > UINT32_MAX / 1000U) {
        errno = EOVERFLOW;
        return NULL;
    }
    return c_source_new_timeout (context, timeoutSeconds * 1000U, func, userData);
}

CSource* c_source_new_timeout_seconds_default (uint32_t timeoutSeconds, CSourceFunc func, void* userData)
{
    return c_source_new_timeout_seconds (c_context_get_thread_default (), timeoutSeconds, func, userData);
}

CSource* c_timeout_source_new (uint32_t timeoutMs)
{
    CSource* source =
        c_source_new_unattached_extended (c_source_native_timeout_prepare, NULL, c_source_native_timeout_dispatch);

    if (source != NULL) {
        source->timeoutMs = timeoutMs;
        if (timeoutMs == 0) {
            source->readyTimeUs = 0;
        } else {
            int64_t nowUs;

            if (c_time_monotonic_us (&nowUs) != 0) {
                c_source_destroy (source);
                return NULL;
            }
            source->readyTimeUs = nowUs + (int64_t)timeoutMs * 1000;
        }
    }
    return source;
}

CSource* c_timeout_source_new_ns (uint64_t timeoutNs)
{
    uint64_t timeoutMs;

    if (timeoutNs > (uint64_t)UINT32_MAX * 1000000U) {
        errno = EOVERFLOW;
        return NULL;
    }
    timeoutMs = timeoutNs / 1000000U;
    if (timeoutNs != 0 && timeoutNs % 1000000U != 0)
        ++timeoutMs;
    return c_timeout_source_new ((uint32_t)timeoutMs);
}

CSource* c_timeout_source_new_seconds (uint32_t timeoutSeconds)
{
    if (timeoutSeconds > UINT32_MAX / 1000U) {
        errno = EOVERFLOW;
        return NULL;
    }
    return c_timeout_source_new (timeoutSeconds * 1000U);
}

uint32_t c_timeout_add (uint32_t timeoutMs, CSourceFunc func, void* userData)
{
    return c_source_add_take (c_source_new_timeout (c_context_default (), timeoutMs, func, userData));
}

uint32_t c_timeout_add_full (int priority, uint32_t timeoutMs, CSourceFunc func, void* userData,
                             CSourceDestroyNotify destroyNotify, void* destroyData)
{
    CSource* source = c_source_new_timeout (c_context_default (), timeoutMs, func, userData);

    if (source == NULL)
        return 0;
    source->destroyNotify = destroyNotify;
    source->destroyData = destroyData;
    if (!c_source_set_priority (source, priority)) {
        c_source_destroy (source);
        return 0;
    }
    return c_source_add_take (source);
}

uint32_t c_timeout_add_once (uint32_t timeoutMs, CSourceFunc func, void* userData)
{
    CSource* source = c_source_new_timeout (c_context_default (), timeoutMs, func, userData);

    if (source == NULL)
        return 0;
    source->once = true;
    return c_source_add_take (source);
}

uint32_t c_timeout_add_seconds (uint32_t timeoutSeconds, CSourceFunc func, void* userData)
{
    return c_source_add_take (c_source_new_timeout_seconds (c_context_default (), timeoutSeconds, func, userData));
}

uint32_t c_timeout_add_seconds_full (int priority, uint32_t timeoutSeconds, CSourceFunc func, void* userData,
                                     CSourceDestroyNotify destroyNotify, void* destroyData)
{
    CSource* source = c_source_new_timeout_seconds (c_context_default (), timeoutSeconds, func, userData);

    if (source == NULL)
        return 0;
    source->destroyNotify = destroyNotify;
    source->destroyData = destroyData;
    if (!c_source_set_priority (source, priority)) {
        c_source_destroy (source);
        return 0;
    }
    return c_source_add_take (source);
}

uint32_t c_timeout_add_seconds_once (uint32_t timeoutSeconds, CSourceFunc func, void* userData)
{
    CSource* source = c_source_new_timeout_seconds (c_context_default (), timeoutSeconds, func, userData);

    if (source == NULL)
        return 0;
    source->once = true;
    return c_source_add_take (source);
}

CSource* c_source_new_readable (CContext* context, intptr_t handle, CSourceFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || func == NULL || handle < 0) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->func = func;
    source->userData = userData;
    source->timeoutMs = 0;
    source->handle = handle;
    source->readable = true;
    source->writable = false;
    source->child = false;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childFunc = NULL;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = false;
    source->customPoll = false;
    source->pollEvents = 0;
    source->timerThread = NULL;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = c_thread_new (c_source_timer_thread, source);
    if (source->timerThread == NULL) {
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_source_new_readable_default (intptr_t handle, CSourceFunc func, void* userData)
{
    return c_source_new_readable (c_context_get_thread_default (), handle, func, userData);
}

CSource* c_source_new_writable (CContext* context, intptr_t handle, CSourceFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || func == NULL || handle < 0) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->func = func;
    source->userData = userData;
    source->timeoutMs = 0;
    source->handle = handle;
    source->readable = false;
    source->writable = true;
    source->child = false;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childFunc = NULL;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = false;
    source->customPoll = false;
    source->pollEvents = 0;
    source->timerThread = NULL;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = c_thread_new (c_source_timer_thread, source);
    if (source->timerThread == NULL) {
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_source_new_writable_default (intptr_t handle, CSourceFunc func, void* userData)
{
    return c_source_new_writable (c_context_get_thread_default (), handle, func, userData);
}

CSource* c_source_new_signal (CContext* context, int signalNumber, CSourceFunc func, void* userData)
{
    CSource* source;
    void*    expected = NULL;

    if (context == NULL || func == NULL || signalNumber <= 0 || signalNumber >= C_SOURCE_SIGNAL_LIMIT) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_calloc (1, sizeof (*source));
    if (source == NULL)
        return NULL;
    source->context = context;
    source->id = c_source_next_id ();
    source->func = func;
    source->userData = userData;
    source->timeoutMs = 0;
    source->handle = 0;
    source->readable = false;
    source->writable = false;
    source->child = false;
    source->signalSource = true;
    source->signalNumber = signalNumber;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childFunc = NULL;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = false;
    source->callbackDone = false;
    source->callbackInFlight = false;
    source->callbackRepeat = false;
    source->timerThread = NULL;
    if (!c_internal_atomic_pointer_compare_exchange (&gsSignalOwners[signalNumber], &expected, source)) {
        c_free (source);
        errno = EBUSY;
        return NULL;
    }
    source->oldSignalHandler = signal (signalNumber, c_source_signal_handler);
    if (source->oldSignalHandler == SIG_ERR) {
        c_internal_atomic_pointer_store (&gsSignalOwners[signalNumber], NULL);
        c_free (source);
        errno = EINVAL;
        return NULL;
    }
    if (!c_internal_mutex_init (&source->callbackMutex)) {
        (void)signal (signalNumber, source->oldSignalHandler);
        c_internal_atomic_pointer_store (&gsSignalOwners[signalNumber], NULL);
        c_free (source);
        errno = EAGAIN;
        return NULL;
    }
    if (!c_internal_condition_init (&source->callbackCondition)) {
        c_internal_mutex_destroy (&source->callbackMutex);
        (void)signal (signalNumber, source->oldSignalHandler);
        c_internal_atomic_pointer_store (&gsSignalOwners[signalNumber], NULL);
        c_free (source);
        errno = EAGAIN;
        return NULL;
    }
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = c_thread_new (c_source_signal_thread, source);
    if (source->timerThread == NULL) {
        c_internal_condition_destroy (&source->callbackCondition);
        c_internal_mutex_destroy (&source->callbackMutex);
        (void)signal (signalNumber, source->oldSignalHandler);
        c_internal_atomic_pointer_store (&gsSignalOwners[signalNumber], NULL);
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_source_new_periodic (CContext* context, uint32_t intervalMs, CSourceFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->func = func;
    source->userData = userData;
    source->timeoutMs = intervalMs;
    source->handle = 0;
    source->readable = false;
    source->writable = false;
    source->child = false;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childFunc = NULL;
    source->exitCode = 0;
    source->periodic = true;
    source->manual = false;
    source->customPoll = false;
    source->pollEvents = 0;
    source->callbackDone = false;
    source->callbackInFlight = false;
    source->callbackRepeat = false;
    source->timerThread = NULL;
    if (!c_internal_mutex_init (&source->callbackMutex)) {
        c_free (source);
        errno = EAGAIN;
        return NULL;
    }
    if (!c_internal_condition_init (&source->callbackCondition)) {
        c_internal_mutex_destroy (&source->callbackMutex);
        c_free (source);
        errno = EAGAIN;
        return NULL;
    }
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = c_thread_new (c_source_periodic_thread, source);
    if (source->timerThread == NULL) {
        c_internal_condition_destroy (&source->callbackCondition);
        c_internal_mutex_destroy (&source->callbackMutex);
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_source_new_periodic_default (uint32_t intervalMs, CSourceFunc func, void* userData)
{
    return c_source_new_periodic (c_context_get_thread_default (), intervalMs, func, userData);
}

CSource* c_source_new_child (CContext* context, CProcess* process, CChildSourceFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || process == NULL || func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->func = NULL;
    source->userData = userData;
    source->timeoutMs = 0;
    source->handle = 0;
    source->readable = false;
    source->writable = false;
    source->child = true;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = process;
    source->childFunc = func;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = false;
    source->customPoll = false;
    source->pollEvents = 0;
    source->timerThread = NULL;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = c_thread_new (c_source_timer_thread, source);
    if (source->timerThread == NULL) {
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_source_new_child_default (CProcess* process, CChildSourceFunc func, void* userData)
{
    return c_source_new_child (c_context_get_thread_default (), process, func, userData);
}

CSource* c_child_watch_source_new (CContext* context, CPid pid, CChildWatchFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || pid <= 0 || func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = c_calloc (1, sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->id = c_source_next_id ();
    source->userData = userData;
    source->timeoutMs = 0;
    source->handle = 0;
    source->readable = false;
    source->writable = false;
    source->child = true;
    source->signalSource = false;
    source->signalNumber = 0;
    source->oldSignalHandler = SIG_DFL;
    source->process = NULL;
    source->childPid = pid;
    source->childFunc = NULL;
    source->childWatchFunc = func;
    source->childReady = false;
    source->exitCode = 0;
    source->periodic = false;
    source->manual = false;
    source->customPoll = false;
    source->pollEvents = 0;
    source->timerThread = NULL;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->destroyed, 0);
    c_internal_atomic_uint32_init (&source->refs, 2);
    c_internal_atomic_uint32_init (&source->priority, c_source_encode_priority (0));
    source->timerThread = c_thread_new (c_source_timer_thread, source);
    if (source->timerThread == NULL) {
        c_free (source);
        return NULL;
    }
    return c_source_registry_add (source);
}

CSource* c_child_watch_pid_source_new (CPid pid)
{
    CSource* source;

    if (pid <= 0) {
        errno = EINVAL;
        return NULL;
    }
    source = c_source_new_unattached_extended (c_source_native_child_watch_prepare, c_source_native_child_watch_check,
                                               c_source_native_child_watch_dispatch);
    if (source == NULL)
        return NULL;
    source->child = true;
    source->childPid = pid;
    return source;
}

uint32_t c_child_watch_add (CProcess* process, CChildSourceFunc func, void* userData)
{
    return c_child_watch_add_full (0, process, func, userData, NULL, NULL);
}

uint32_t c_child_watch_add_full (int priority, CProcess* process, CChildSourceFunc func, void* userData,
                                 CSourceDestroyNotify destroyNotify, void* destroyData)
{
    CSource* source = c_source_new_child (c_context_default (), process, func, userData);

    if (source == NULL)
        return 0;
    source->destroyNotify = destroyNotify;
    source->destroyData = destroyData;
    if (!c_source_set_priority (source, priority)) {
        c_source_destroy (source);
        return 0;
    }
    return c_source_add_take (source);
}

uint32_t c_child_watch_pid_add (CPid pid, CChildWatchFunc func, void* userData)
{
    return c_child_watch_pid_add_full (0, pid, func, userData, NULL, NULL);
}

uint32_t c_child_watch_pid_add_full (int priority, CPid pid, CChildWatchFunc func, void* userData,
                                     CSourceDestroyNotify destroyNotify, void* destroyData)
{
    CSource* source = c_child_watch_source_new (c_context_default (), pid, func, userData);

    if (source == NULL)
        return 0;
    source->destroyNotify = destroyNotify;
    source->destroyData = destroyData;
    if (!c_source_set_priority (source, priority)) {
        c_source_destroy (source);
        return 0;
    }
    return c_source_add_take (source);
}

bool c_source_destroy (CSource* source)
{
    uint32_t expected = 1;

    if (source == NULL) {
        return true;
    }
    if (c_internal_atomic_uint32_fetch_add (&source->destroyed, 1) != 0)
        return false;
    if (!c_internal_atomic_uint32_compare_exchange (&source->active, &expected, 0)) {
        c_source_registry_remove (source);
        c_source_release (source);
        return true;
    }
    if (source->periodic || source->signalSource) {
        c_internal_mutex_lock (&source->callbackMutex);
        c_internal_condition_notify_all (&source->callbackCondition);
        while (source->callbackInFlight)
            c_internal_condition_wait (&source->callbackCondition, &source->callbackMutex);
        c_internal_mutex_unlock (&source->callbackMutex);
    }
    if (source->timerThread != NULL) {
        (void)c_thread_join (source->timerThread);
        (void)c_thread_free (source->timerThread);
        source->timerThread = NULL;
    }
    if (source->registered) {
        source->registered = false;
        (void)c_context_source_unregister (source->context, source);
    }
    if (source->signalSource)
        (void)signal (source->signalNumber, source->oldSignalHandler);
    if (source->periodic || source->signalSource) {
        c_internal_condition_destroy (&source->callbackCondition);
        c_internal_mutex_destroy (&source->callbackMutex);
    }
    if (source->signalSource)
        c_internal_atomic_pointer_store (&gsSignalOwners[source->signalNumber], NULL);
    c_source_registry_remove (source);
    c_source_release (source);
    return true;
}

bool c_source_is_destroyed (const CSource* source)
{
    if (source == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_internal_atomic_uint32_load (&source->destroyed) != 0 ||
           c_internal_atomic_uint32_load (&source->active) == 0;
}

uint32_t c_source_get_id (const CSource* source)
{
    if (source == NULL) {
        errno = EINVAL;
        return 0;
    }
    return source->id;
}

bool c_source_destroy_with_id (CSource* source, uint32_t id)
{
    if (source == NULL || id == 0 || source->id != id) {
        errno = EINVAL;
        return false;
    }
    return c_source_destroy (source);
}

bool c_source_destroy_by_id (uint32_t id)
{
    CSourceRegistryEntry* entry;
    CSource*              source = NULL;

    if (id == 0) {
        errno = EINVAL;
        return false;
    }
    c_once_call (&gsSourceRegistryOnce, c_source_registry_init, NULL);
    if (!gsSourceRegistryReady) {
        errno = ENOMEM;
        return false;
    }
    c_internal_mutex_lock (&gsSourceRegistryMutex);
    for (entry = gsSourceRegistry; entry != NULL; entry = entry->next) {
        if (entry->source->id == id) {
            source = entry->source;
            (void)c_internal_atomic_uint32_fetch_add (&source->refs, 1);
            break;
        }
    }
    c_internal_mutex_unlock (&gsSourceRegistryMutex);
    if (source == NULL) {
        errno = ENOENT;
        return false;
    }
    (void)c_source_destroy (source);
    c_source_release (source);
    return true;
}

bool c_source_remove (uint32_t id)
{
    return c_source_destroy_by_id (id);
}

bool c_source_remove_by_user_data (void* userData)
{
    CSource* source = c_source_registry_find_global (c_source_registry_match_user_data, userData);

    if (source == NULL)
        return false;
    (void)c_source_destroy (source);
    c_source_release (source);
    return true;
}

bool c_source_remove_by_funcs_user_data (const CSourceFuncs* funcs, void* userData)
{
    CSourceFuncsUserDataMatch match;
    CSource*                  source;

    if (funcs == NULL) {
        errno = EINVAL;
        return false;
    }
    match.funcs = funcs;
    match.userData = userData;
    source = c_source_registry_find_global (c_source_registry_match_funcs_user_data, &match);
    if (source == NULL)
        return false;
    (void)c_source_destroy (source);
    c_source_release (source);
    return true;
}

CSource* c_context_find_source_by_id (CContext* context, uint32_t id)
{
    if (context == NULL || id == 0) {
        errno = EINVAL;
        return NULL;
    }
    return c_source_registry_find (context, c_source_registry_match_id, &id);
}

CSource* c_context_find_source_by_user_data (CContext* context, void* userData)
{
    if (context == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_source_registry_find (context, c_source_registry_match_user_data, userData);
}

CSource* c_context_find_source_by_funcs_user_data (CContext* context, const CSourceFuncs* funcs, void* userData)
{
    CSourceFuncsUserDataMatch match;

    if (context == NULL || funcs == NULL) {
        errno = EINVAL;
        return NULL;
    }
    match.funcs = funcs;
    match.userData = userData;
    return c_source_registry_find (context, c_source_registry_match_funcs_user_data, &match);
}

CSource* c_source_ref (CSource* source)
{
    if (source == NULL) {
        errno = EINVAL;
        return NULL;
    }
    (void)c_internal_atomic_uint32_fetch_add (&source->refs, 1);
    return source;
}

void c_source_unref (CSource* source)
{
    if (source != NULL)
        c_source_release (source);
}

CSource* c_source_get_current (void)
{
    CSourceDispatchState* state = c_source_dispatch_state_get ();

    return state == NULL ? NULL : state->current;
}

unsigned int c_context_depth (void)
{
    CSourceDispatchState* state = c_source_dispatch_state_get ();

    return state == NULL ? 0 : state->depth;
}

bool c_source_set_name (CSource* source, const char* name)
{
    char* copy = NULL;

    if (source == NULL || name == NULL) {
        errno = EINVAL;
        return false;
    }
    copy = c_strdup (name);
    if (copy == NULL)
        return false;
    c_free (source->name);
    source->name = copy;
    return true;
}

bool c_source_set_static_name (CSource* source, const char* name)
{
    return c_source_set_name (source, name);
}

bool c_source_set_name_by_id (uint32_t id, const char* name)
{
    CSource* source;
    bool     result;

    if (id == 0 || name == NULL) {
        errno = EINVAL;
        return false;
    }
    source = c_source_registry_find_global (c_source_registry_match_id, &id);
    if (source == NULL)
        return false;
    result = c_source_set_name (source, name);
    c_source_release (source);
    return result;
}

bool c_source_get_name (const CSource* source, const char** name)
{
    if (source == NULL || name == NULL) {
        errno = EINVAL;
        return false;
    }
    *name = source->name;
    return true;
}

bool c_source_get_time (CSource* source, int64_t* timeUs)
{
    if (source == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_context_get_time (source->context, timeUs);
}

bool c_source_get_time_ns (CSource* source, uint64_t* timeNs)
{
    int64_t timeUs;

    if (timeNs == NULL) {
        errno = EINVAL;
        return false;
    }
    if (!c_source_get_time (source, &timeUs))
        return false;
    *timeNs = (uint64_t)timeUs * 1000U;
    return true;
}

bool c_source_set_dispose_function (CSource* source, CSourceDisposeFunc dispose, void* userData)
{
    if (source == NULL || dispose == NULL) {
        errno = EINVAL;
        return false;
    }
    source->dispose = dispose;
    source->disposeData = userData;
    return true;
}

bool c_source_set_priority (CSource* source, int priority)
{
    if (source == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_atomic_uint32_store (&source->priority, c_source_encode_priority (priority));
    return true;
}

bool c_source_get_priority (const CSource* source, int* priority)
{
    if (source == NULL || priority == NULL) {
        errno = EINVAL;
        return false;
    }
    *priority = c_source_priority_value (source);
    return true;
}

bool c_idle_remove_by_data (void* userData)
{
    if (userData == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_source_remove_by_user_data (userData);
}
