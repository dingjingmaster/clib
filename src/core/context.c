#include "context.h"

#include "source.h"

#include "internal/portability/atomic.h"
#include "internal/portability/wait.h"

#include <clib/memory.h>
#include <clib/once.h>
#include <clib/thread.h>
#include <clib/time.h>
#include <clib/tls.h>
#include <clib/wakeup.h>

#include <errno.h>
#include <limits.h>
#include <string.h>

typedef struct _CContextDefault
{
    CContext*                context;
    struct _CContextDefault* previous;
} CContextDefault;

static CTlsKey   gsContextDefaultKey = C_TLS_KEY_INVALID;
static COnce     gsContextDefaultOnce = C_ONCE_INIT;
static CContext* gsContextGlobalDefault;
static COnce     gsContextGlobalDefaultOnce = C_ONCE_INIT;

static void c_context_default_destroy (void* value)
{
    CContextDefault* current = (CContextDefault*)value;

    while (current != NULL) {
        CContextDefault* previous = current->previous;
        c_free (current);
        current = previous;
    }
}

static void c_context_default_init (void* userData)
{
    (void)userData;
    (void)c_tls_key_new_full (&gsContextDefaultKey, c_context_default_destroy);
}

static bool c_context_default_ready (void)
{
    c_once_call (&gsContextDefaultOnce, c_context_default_init, NULL);
    if (gsContextDefaultKey == C_TLS_KEY_INVALID) {
        errno = ENOSPC;
        return false;
    }
    return true;
}

typedef struct _CContextTask
{
    CContextTaskFunc      func;
    void*                 userData;
    CContextDestroyNotify destroyNotify;
    void*                 destroyData;
    int                   priority;
    struct _CContextTask* next;
} CContextTask;

struct _CContextSource
{
    void*                      source;
    CContextSourceQueryFunc    query;
    CContextSourceDispatchFunc dispatch;
    CContextSourcePollFunc     poll;
    CContextSourcePollManyFunc pollMany;
    CContextSourcePriorityFunc priority;
    CContextSourceRefFunc      ref;
    CContextSourceRefFunc      unref;
    CInternalAtomicUint32      refs;
    struct _CContextSource*    next;
};

struct _CContext
{
    CContextTask*         head;
    CContextSource*       sources;
    CInternalAtomicUint32 refs;
    CInternalMutex        mutex;
    CInternalCondition    condition;
    CWakeup               wakeup;
    CContextPollFunc      pollFunc;
    void*                 pollUserData;
    bool                  closed;
    CThreadId             owner;
    bool                  acquired;
};

static CContextSource* c_context_source_ref (CContext* context, CContextSource* entry)
{
    (void)context;
    (void)c_internal_atomic_uint32_fetch_add (&entry->refs, 1);
    entry->ref (entry->source);
    return entry;
}

static void c_context_source_unref (CContextSource* entry)
{
    entry->unref (entry->source);
    if (c_internal_atomic_uint32_fetch_add (&entry->refs, UINT32_MAX) == 1)
        c_free (entry);
}

static bool c_context_source_register_impl (CContext* context, void* source, CContextSourceQueryFunc query,
                                            CContextSourceDispatchFunc dispatch, CContextSourcePollFunc poll,
                                            CContextSourcePollManyFunc pollMany, CContextSourcePriorityFunc priority,
                                            CContextSourceRefFunc ref, CContextSourceRefFunc unref)
{
    CContextSource* entry;

    if (context == NULL || source == NULL || query == NULL || dispatch == NULL || ref == NULL || unref == NULL) {
        errno = EINVAL;
        return false;
    }
    entry = c_malloc (sizeof (*entry));
    if (entry == NULL)
        return false;
    entry->source = source;
    entry->query = query;
    entry->dispatch = dispatch;
    entry->poll = poll;
    entry->pollMany = pollMany;
    entry->priority = priority;
    entry->ref = ref;
    entry->unref = unref;
    c_internal_atomic_uint32_init (&entry->refs, 1);
    c_internal_mutex_lock (&context->mutex);
    if (context->closed) {
        c_internal_mutex_unlock (&context->mutex);
        c_free (entry);
        errno = EPIPE;
        return false;
    }
    entry->next = context->sources;
    context->sources = entry;
    ref (source);
    c_internal_mutex_unlock (&context->mutex);
    (void)c_context_wakeup (context);
    return true;
}

bool c_context_source_register_full (CContext* context, void* source, CContextSourceQueryFunc query,
                                     CContextSourceDispatchFunc dispatch, CContextSourcePollFunc poll,
                                     CContextSourceRefFunc ref, CContextSourceRefFunc unref)
{
    return c_context_source_register_impl (context, source, query, dispatch, poll, NULL, NULL, ref, unref);
}

bool c_context_source_register_full_many (CContext* context, void* source, CContextSourceQueryFunc query,
                                          CContextSourceDispatchFunc dispatch, CContextSourcePollManyFunc pollMany,
                                          CContextSourceRefFunc ref, CContextSourceRefFunc unref)
{
    return c_context_source_register_impl (context, source, query, dispatch, NULL, pollMany, NULL, ref, unref);
}

bool c_context_source_register_full_many_priority (CContext* context, void* source, CContextSourceQueryFunc query,
                                                   CContextSourceDispatchFunc dispatch,
                                                   CContextSourcePollManyFunc pollMany,
                                                   CContextSourcePriorityFunc priority, CContextSourceRefFunc ref,
                                                   CContextSourceRefFunc unref)
{
    return c_context_source_register_impl (context, source, query, dispatch, NULL, pollMany, priority, ref, unref);
}

bool c_context_source_register (CContext* context, void* source, CContextSourceQueryFunc query,
                                CContextSourceDispatchFunc dispatch, CContextSourceRefFunc ref,
                                CContextSourceRefFunc unref)
{
    return c_context_source_register_full (context, source, query, dispatch, NULL, ref, unref);
}

bool c_context_source_unregister (CContext* context, void* source)
{
    CContextSource** cursor;
    CContextSource*  entry;

    if (context == NULL || source == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    cursor = &context->sources;
    while (*cursor != NULL && (*cursor)->source != source)
        cursor = &(*cursor)->next;
    if (*cursor == NULL) {
        c_internal_mutex_unlock (&context->mutex);
        errno = ENOENT;
        return false;
    }
    entry = *cursor;
    *cursor = entry->next;
    c_internal_mutex_unlock (&context->mutex);
    c_context_source_unref (entry);
    (void)c_context_wakeup (context);
    return true;
}

static void c_context_task_list_free (CContextTask* task)
{
    while (task != NULL) {
        CContextTask* next = task->next;

        if (task->destroyNotify != NULL)
            task->destroyNotify (task->destroyData);
        c_free (task);
        task = next;
    }
}

static int c_context_source_priority (CContextSource* entry)
{
    return entry->priority == NULL ? 0 : entry->priority (entry->source);
}

static CContextSource* c_context_find_ready_source (CContext* context, int64_t* timeoutUs, int* priority,
                                                    int maxPriority)
{
    CContextSource** entries;
    CContextSource*  entry;
    CContextSource*  ready = NULL;
    size_t           count = 0;
    size_t           index;
    int              readyPriority = INT_MAX;

    *timeoutUs = -1;
    if (priority != NULL)
        *priority = 0;
    c_internal_mutex_lock (&context->mutex);
    for (entry = context->sources; entry != NULL; entry = entry->next)
        ++count;
    entries = count == 0 ? NULL : c_malloc_array (count, sizeof (*entries));
    if (count != 0 && entries == NULL) {
        c_internal_mutex_unlock (&context->mutex);
        return NULL;
    }
    index = 0;
    for (entry = context->sources; entry != NULL; entry = entry->next)
        entries[index++] = c_context_source_ref (context, entry);
    c_internal_mutex_unlock (&context->mutex);
    for (index = 0; index < count; ++index) {
        int64_t sourceTimeoutUs = -1;
        bool    isReady = false;
        int     sourcePriority = c_context_source_priority (entries[index]);

        if (sourcePriority > maxPriority) {
            c_context_source_unref (entries[index]);
            continue;
        }
        if (entries[index]->query (entries[index]->source, &sourceTimeoutUs, &isReady)) {
            if (sourceTimeoutUs >= 0 && (*timeoutUs < 0 || sourceTimeoutUs < *timeoutUs))
                *timeoutUs = sourceTimeoutUs;
            if (isReady && sourcePriority <= maxPriority && (ready == NULL || sourcePriority < readyPriority)) {
                if (ready != NULL)
                    c_context_source_unref (ready);
                ready = entries[index];
                readyPriority = sourcePriority;
                continue;
            }
        }
        c_context_source_unref (entries[index]);
    }
    c_free (entries);
    if (ready != NULL && priority != NULL)
        *priority = readyPriority;
    return ready;
}

static bool c_context_dispatch_source (CContextSource* source)
{
    bool repeat = source->dispatch (source->source);

    c_context_source_unref (source);
    return repeat;
}

static uint32_t c_context_timeout_ms_from_us (int64_t timeoutUs)
{
    return timeoutUs < 0 ? UINT32_MAX
                         : (timeoutUs > (int64_t)UINT32_MAX * 1000 ? UINT32_MAX : (uint32_t)((timeoutUs + 999) / 1000));
}

static bool c_context_wait_poll (CContext* context, int64_t maxTimeoutUs)
{
    CPollFd* pollFds;
    size_t   required = 0;
    size_t   capacity;
    int64_t  timeoutUs = -1;
    uint32_t timeoutMs;
    int      result;
    bool     interrupted;

    if (c_context_query (context, INT_MAX, &timeoutUs, NULL, 0, &required) < 0)
        return false;
    capacity = required;
    pollFds = capacity == 0 ? NULL : c_malloc_array (capacity, sizeof (*pollFds));
    if (capacity != 0 && pollFds == NULL)
        return false;
    if (c_context_query (context, INT_MAX, &timeoutUs, pollFds, capacity, &required) < 0) {
        c_free (pollFds);
        return false;
    }
    if (maxTimeoutUs >= 0 && (timeoutUs < 0 || maxTimeoutUs < timeoutUs))
        timeoutUs = maxTimeoutUs;
    timeoutMs = c_context_timeout_ms_from_us (timeoutUs);
    result = context->pollFunc != NULL ? context->pollFunc (pollFds, capacity, timeoutMs, context->pollUserData)
                                       : c_poll_wait (pollFds, capacity, timeoutMs);
    if (result >= 0 && capacity != 0 && pollFds[0].revents != 0)
        (void)c_wakeup_consume (&context->wakeup);
    interrupted = result < 0 && errno == EINTR;
    c_free (pollFds);
    /* Recheck sources and the deadline after a signal interrupts poll. */
    return result >= 0 || interrupted;
}

CContext* c_context_new (void)
{
    CContext* context = (CContext*)c_malloc (sizeof (*context));

    if (context == NULL) {
        return NULL;
    }
    context->head = NULL;
    context->sources = NULL;
    c_internal_atomic_uint32_init (&context->refs, 1);
    if (!c_internal_mutex_init (&context->mutex)) {
        c_free (context);
        errno = EAGAIN;
        return NULL;
    }
    if (!c_internal_condition_init (&context->condition)) {
        c_internal_mutex_destroy (&context->mutex);
        c_free (context);
        errno = EAGAIN;
        return NULL;
    }
    if (c_wakeup_init (&context->wakeup) != 0) {
        c_internal_condition_destroy (&context->condition);
        c_internal_mutex_destroy (&context->mutex);
        c_free (context);
        return NULL;
    }
    context->closed = false;
    context->pollFunc = NULL;
    context->pollUserData = NULL;
    context->owner = C_THREAD_ID_INVALID;
    context->acquired = false;
    return context;
}

static void c_context_global_default_init (void* userData)
{
    (void)userData;
    gsContextGlobalDefault = c_context_new ();
}

CContext* c_context_ref (CContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return NULL;
    }
    (void)c_internal_atomic_uint32_fetch_add (&context->refs, 1);
    return context;
}

void c_context_unref (CContext* context)
{
    if (context == NULL)
        return;
    if (c_internal_atomic_uint32_fetch_add (&context->refs, UINT32_MAX) == 1)
        (void)c_context_free (context);
}

CContext* c_context_default (void)
{
    c_once_call (&gsContextGlobalDefaultOnce, c_context_global_default_init, NULL);
    return gsContextGlobalDefault;
}

CContext* c_context_ref_thread_default (void)
{
    CContext* context = c_context_get_thread_default ();

    if (context == NULL)
        context = c_context_default ();
    return c_context_ref (context);
}

bool c_context_invoke (CContext* context, CContextTaskFunc func, void* userData)
{
    return c_context_invoke_priority (context, 0, func, userData);
}

bool c_context_invoke_priority (CContext* context, int priority, CContextTaskFunc func, void* userData)
{
    return c_context_invoke_full (context, priority, func, userData, NULL, NULL);
}

bool c_context_invoke_full (CContext* context, int priority, CContextTaskFunc func, void* userData,
                            CContextDestroyNotify destroyNotify, void* destroyData)
{
    CContextTask*  task;
    CContextTask** cursor;

    if (context == NULL || func == NULL) {
        errno = EINVAL;
        return false;
    }
    task = (CContextTask*)c_malloc (sizeof (*task));
    if (task == NULL) {
        return false;
    }
    task->func = func;
    task->userData = userData;
    task->destroyNotify = destroyNotify;
    task->destroyData = destroyData;
    task->priority = priority;
    task->next = NULL;
    c_internal_mutex_lock (&context->mutex);
    if (context->closed) {
        c_internal_mutex_unlock (&context->mutex);
        c_free (task);
        errno = EPIPE;
        return false;
    }
    cursor = &context->head;
    while (*cursor != NULL && (*cursor)->priority <= priority)
        cursor = &(*cursor)->next;
    task->next = *cursor;
    *cursor = task;
    c_internal_condition_notify_all (&context->condition);
    (void)c_wakeup_signal (&context->wakeup);
    c_internal_mutex_unlock (&context->mutex);
    return true;
}

bool c_context_get_time (CContext* context, int64_t* timeUs)
{
    if (context == NULL || timeUs == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_time_monotonic_us (timeUs) == 0;
}

bool c_context_iteration (CContext* context, bool mayBlock)
{
    CContextTask*   task;
    CContextSource* source;
    int64_t         timeoutUs;
    int             taskPriority;
    int             maxSourcePriority;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    for (;;) {
        c_internal_mutex_lock (&context->mutex);
        (void)c_wakeup_consume (&context->wakeup);
        taskPriority = context->head == NULL ? INT_MAX : context->head->priority;
        c_internal_mutex_unlock (&context->mutex);
        maxSourcePriority = taskPriority == INT_MIN ? INT_MIN : taskPriority - 1;
        source =
            taskPriority == INT_MIN ? NULL : c_context_find_ready_source (context, &timeoutUs, NULL, maxSourcePriority);
        if (source != NULL) {
            (void)c_context_dispatch_source (source);
            return true;
        }
        c_internal_mutex_lock (&context->mutex);
        if (context->head != NULL && context->head->priority == taskPriority) {
            task = context->head;
            context->head = task->next;
            c_internal_mutex_unlock (&context->mutex);
            task->func (task->userData);
            if (task->destroyNotify != NULL)
                task->destroyNotify (task->destroyData);
            c_free (task);
            return true;
        }
        if (context->closed) {
            c_internal_mutex_unlock (&context->mutex);
            return false;
        }
        c_internal_mutex_unlock (&context->mutex);
        source = c_context_find_ready_source (context, &timeoutUs, NULL, INT_MAX);
        if (source != NULL) {
            (void)c_context_dispatch_source (source);
            return true;
        }
        if (!mayBlock)
            return false;
        if (!c_context_wait_poll (context, timeoutUs))
            return false;
    }
}

bool c_context_iteration_timeout (CContext* context, uint32_t timeoutMs)
{
    CContextTask*   task;
    CContextSource* source;
    int64_t         nowUs;
    int64_t         deadlineUs;
    int64_t         sourceTimeoutUs;
    int             taskPriority;
    int             maxSourcePriority;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    if (c_time_monotonic_us (&nowUs) != 0)
        return false;
    if ((int64_t)timeoutMs > (INT64_MAX - nowUs) / 1000)
        deadlineUs = INT64_MAX;
    else
        deadlineUs = nowUs + (int64_t)timeoutMs * 1000;
    for (;;) {
        c_internal_mutex_lock (&context->mutex);
        (void)c_wakeup_consume (&context->wakeup);
        taskPriority = context->head == NULL ? INT_MAX : context->head->priority;
        c_internal_mutex_unlock (&context->mutex);
        maxSourcePriority = taskPriority == INT_MIN ? INT_MIN : taskPriority - 1;
        source = taskPriority == INT_MIN
                     ? NULL
                     : c_context_find_ready_source (context, &sourceTimeoutUs, NULL, maxSourcePriority);
        if (source != NULL) {
            (void)c_context_dispatch_source (source);
            return true;
        }
        c_internal_mutex_lock (&context->mutex);
        if (context->head != NULL && context->head->priority == taskPriority) {
            task = context->head;
            context->head = task->next;
            c_internal_mutex_unlock (&context->mutex);
            task->func (task->userData);
            if (task->destroyNotify != NULL)
                task->destroyNotify (task->destroyData);
            c_free (task);
            return true;
        }
        if (context->closed) {
            c_internal_mutex_unlock (&context->mutex);
            return false;
        }
        c_internal_mutex_unlock (&context->mutex);

        source = c_context_find_ready_source (context, &sourceTimeoutUs, NULL, INT_MAX);
        if (source != NULL) {
            (void)c_context_dispatch_source (source);
            return true;
        }
        if (c_time_monotonic_us (&nowUs) != 0)
            return false;
        {
            int64_t remainingUs = deadlineUs - nowUs;

            if (remainingUs <= 0) {
                errno = ETIMEDOUT;
                return false;
            }
            if (sourceTimeoutUs >= 0 && sourceTimeoutUs < remainingUs)
                remainingUs = sourceTimeoutUs;
            if (!c_context_wait_poll (context, remainingUs))
                return false;
        }
    }
}

bool c_context_pending (const CContext* context)
{
    CContextSource* source;
    bool            result;
    int64_t         timeoutUs;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock ((CInternalMutex*)&context->mutex);
    result = context->head != NULL;
    c_internal_mutex_unlock ((CInternalMutex*)&context->mutex);
    if (result)
        return true;
    source = c_context_find_ready_source ((CContext*)context, &timeoutUs, NULL, INT_MAX);
    if (source == NULL)
        return false;
    c_context_source_unref (source);
    return true;
}

bool c_context_prepare (CContext* context, int* priority, bool* ready, int64_t* timeoutUs)
{
    CContextSource* source;
    int             taskPriority = INT_MAX;
    int             sourcePriority = 0;

    if (context == NULL || priority == NULL || ready == NULL || timeoutUs == NULL) {
        errno = EINVAL;
        return false;
    }
    *priority = 0;
    *ready = false;
    *timeoutUs = -1;
    c_internal_mutex_lock (&context->mutex);
    if (context->head != NULL) {
        *ready = true;
        taskPriority = context->head->priority;
        *priority = taskPriority;
    }
    c_internal_mutex_unlock (&context->mutex);
    source = c_context_find_ready_source (context, timeoutUs, &sourcePriority, INT_MAX);
    if (source != NULL) {
        *ready = true;
        if (taskPriority == INT_MAX || sourcePriority < taskPriority)
            *priority = sourcePriority;
        c_context_source_unref (source);
    }
    return true;
}

int c_context_query (CContext* context, int priority, int64_t* timeoutUs, CPollFd* fds, size_t capacity,
                     size_t* required)
{
    CContextSource** entries;
    CContextSource*  entry;
    CPollFd          pollFd;
    size_t           sourceCount = 0;
    size_t           count = 0;
    size_t           index;

    if (context == NULL || timeoutUs == NULL || required == NULL || (capacity != 0 && fds == NULL)) {
        errno = EINVAL;
        return -1;
    }
    (void)priority;
    *timeoutUs = -1;
    c_internal_mutex_lock (&context->mutex);
    for (entry = context->sources; entry != NULL; entry = entry->next)
        ++sourceCount;
    entries = sourceCount == 0 ? NULL : c_malloc_array (sourceCount, sizeof (*entries));
    if (sourceCount != 0 && entries == NULL) {
        c_internal_mutex_unlock (&context->mutex);
        return -1;
    }
    index = 0;
    for (entry = context->sources; entry != NULL; entry = entry->next)
        entries[index++] = c_context_source_ref (context, entry);
    c_internal_mutex_unlock (&context->mutex);
    if (count < capacity) {
        fds[count].handle = c_wakeup_handle (&context->wakeup);
        fds[count].events = C_POLL_IN;
        fds[count].revents = 0;
    }
    ++count;
    for (index = 0; index < sourceCount; ++index) {
        int64_t sourceTimeoutUs = -1;
        bool    sourceReady = false;
        size_t  sourceRequired = 0;
        int     sourcePriority;
        entry = entries[index];
        sourcePriority = c_context_source_priority (entry);
        if (sourcePriority > priority) {
            c_context_source_unref (entry);
            continue;
        }
        if (entry->query (entry->source, &sourceTimeoutUs, &sourceReady)) {
            if (sourceReady)
                *timeoutUs = 0;
            else if (sourceTimeoutUs >= 0 && (*timeoutUs < 0 || sourceTimeoutUs < *timeoutUs))
                *timeoutUs = sourceTimeoutUs;
        }
        if (entry->pollMany != NULL) {
            size_t   remaining = count < capacity ? capacity - count : 0;
            CPollFd* target = remaining == 0 ? NULL : fds + count;

            if (entry->pollMany (entry->source, target, remaining, &sourceRequired) != 0) {
                while (index < sourceCount)
                    c_context_source_unref (entries[index++]);
                c_free (entries);
                return -1;
            }
            count += sourceRequired;
        } else if (entry->poll != NULL && entry->poll (entry->source, &pollFd)) {
            if (count < capacity)
                fds[count] = pollFd;
            ++count;
        }
        c_context_source_unref (entry);
    }
    c_free (entries);
    *required = count;
    return count > (size_t)INT_MAX ? INT_MAX : (int)count;
}

bool c_context_check (CContext* context, int priority, const CPollFd* fds, size_t count, bool* ready)
{
    CContextSource* source;
    int64_t         timeoutUs;
    size_t          index;

    if (context == NULL || ready == NULL || (count != 0 && fds == NULL)) {
        errno = EINVAL;
        return false;
    }
    *ready = false;
    for (index = 0; index < count; ++index)
        if (fds[index].revents != 0)
            *ready = true;
    c_internal_mutex_lock (&context->mutex);
    if (context->head != NULL && context->head->priority <= priority)
        *ready = true;
    c_internal_mutex_unlock (&context->mutex);
    source = c_context_find_ready_source (context, &timeoutUs, NULL, priority);
    if (source != NULL) {
        *ready = true;
        c_context_source_unref (source);
    }
    return true;
}

bool c_context_dispatch (CContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_context_iteration (context, false);
}

bool c_context_acquire (CContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    if (context->closed) {
        c_internal_mutex_unlock (&context->mutex);
        errno = EPIPE;
        return false;
    }
    if (context->acquired) {
        c_internal_mutex_unlock (&context->mutex);
        errno = EBUSY;
        return false;
    }
    context->owner = c_thread_self ();
    context->acquired = true;
    c_internal_mutex_unlock (&context->mutex);
    return true;
}

bool c_context_release (CContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    if (!context->acquired || !c_thread_equal (context->owner, c_thread_self ())) {
        c_internal_mutex_unlock (&context->mutex);
        errno = EPERM;
        return false;
    }
    context->owner = C_THREAD_ID_INVALID;
    context->acquired = false;
    c_internal_mutex_unlock (&context->mutex);
    return true;
}

bool c_context_is_owner (const CContext* context)
{
    bool result;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock ((CInternalMutex*)&context->mutex);
    result = context->acquired && c_thread_equal (context->owner, c_thread_self ());
    c_internal_mutex_unlock ((CInternalMutex*)&context->mutex);
    return result;
}

bool c_context_is_closed (const CContext* context)
{
    bool result;
    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock ((CInternalMutex*)&context->mutex);
    result = context->closed;
    c_internal_mutex_unlock ((CInternalMutex*)&context->mutex);
    return result;
}

bool c_context_close (CContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    if (!context->closed) {
        context->closed = true;
        c_internal_condition_notify_all (&context->condition);
    }
    c_internal_mutex_unlock (&context->mutex);
    return c_wakeup_signal (&context->wakeup) == 0;
}

intptr_t c_context_handle (const CContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return (intptr_t)-1;
    }
    return c_wakeup_handle (&context->wakeup);
}

bool c_context_wakeup (CContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    c_internal_condition_notify_all (&context->condition);
    c_internal_mutex_unlock (&context->mutex);
    return c_wakeup_signal (&context->wakeup) == 0;
}

int c_context_poll (CContext* context, CPollFd* fds, size_t count, uint32_t timeoutMs)
{
    CPollFd*        pollFds;
    size_t          pollCount;
    size_t          index;
    size_t          readyCount = 0;
    intptr_t        wakeupHandle;
    int             result;
    bool            pending;
    CContextSource* source;

    if (context == NULL || (count != 0 && fds == NULL)) {
        errno = EINVAL;
        return -1;
    }
    if (count == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    c_internal_mutex_lock (&context->mutex);
    pending = context->head != NULL;
    c_internal_mutex_unlock (&context->mutex);
    if (!pending) {
        source = c_context_find_ready_source (context, &(int64_t){0}, NULL, INT_MAX);
        pending = source != NULL;
        if (source != NULL)
            c_context_source_unref (source);
    }
    if (pending)
        timeoutMs = 0;
    wakeupHandle = c_wakeup_handle (&context->wakeup);
    pollCount = count + 1;
    pollFds = c_malloc_array (pollCount, sizeof (*pollFds));
    if (pollFds == NULL)
        return -1;
    if (count != 0)
        memcpy (pollFds, fds, count * sizeof (*fds));
    pollFds[count].handle = wakeupHandle;
    pollFds[count].events = C_POLL_IN;
    pollFds[count].revents = 0;
    result = context->pollFunc != NULL ? context->pollFunc (pollFds, pollCount, timeoutMs, context->pollUserData)
                                       : c_poll_wait (pollFds, pollCount, timeoutMs);
    if (result < 0) {
        c_free (pollFds);
        return -1;
    }
    if (count != 0)
        memcpy (fds, pollFds, count * sizeof (*fds));
    for (index = 0; index < count; ++index)
        if (pollFds[index].revents != 0)
            ++readyCount;
    if (pollFds[count].revents != 0)
        (void)c_wakeup_consume (&context->wakeup);
    c_free (pollFds);
    return (int)readyCount;
}

bool c_context_set_poll_func (CContext* context, CContextPollFunc pollFunc, void* userData)
{
    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    context->pollFunc = pollFunc;
    context->pollUserData = userData;
    c_internal_mutex_unlock (&context->mutex);
    return true;
}

bool c_context_get_poll_func (CContext* context, CContextPollFunc* pollFunc, void** userData)
{
    if (context == NULL || pollFunc == NULL || userData == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    *pollFunc = context->pollFunc;
    *userData = context->pollUserData;
    c_internal_mutex_unlock (&context->mutex);
    return true;
}

bool c_context_free (CContext* context)
{
    if (context == NULL) {
        return true;
    }
    if (!c_context_close (context))
        return false;
    c_internal_mutex_lock (&context->mutex);
    c_context_task_list_free (context->head);
    context->head = NULL;
    c_internal_mutex_unlock (&context->mutex);
    c_internal_condition_destroy (&context->condition);
    c_internal_mutex_destroy (&context->mutex);
    c_wakeup_clear (&context->wakeup);
    c_free (context);
    return true;
}

CContext* c_context_get_thread_default (void)
{
    CContextDefault* current;

    if (!c_context_default_ready ())
        return NULL;
    current = (CContextDefault*)c_tls_get (gsContextDefaultKey);
    return current == NULL ? NULL : current->context;
}

bool c_context_push_thread_default (CContext* context)
{
    CContextDefault* current;
    CContextDefault* entry;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    if (!c_context_default_ready ())
        return false;
    current = (CContextDefault*)c_tls_get (gsContextDefaultKey);
    entry = (CContextDefault*)c_malloc (sizeof (*entry));
    if (entry == NULL)
        return false;
    entry->context = context;
    entry->previous = current;
    if (!c_tls_set (gsContextDefaultKey, entry)) {
        c_free (entry);
        return false;
    }
    return true;
}

bool c_context_pop_thread_default (CContext* context)
{
    CContextDefault* current;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    if (!c_context_default_ready ())
        return false;
    current = (CContextDefault*)c_tls_get (gsContextDefaultKey);
    if (current == NULL || current->context != context) {
        errno = EINVAL;
        return false;
    }
    if (!c_tls_set (gsContextDefaultKey, current->previous)) {
        errno = EINVAL;
        return false;
    }
    c_free (current);
    return true;
}
