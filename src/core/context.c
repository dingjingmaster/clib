#include "context.h"

#include "internal/portability/wait.h"

#include <clib/memory.h>
#include <clib/once.h>
#include <clib/thread.h>
#include <clib/time.h>
#include <clib/tls.h>
#include <clib/wakeup.h>

#include <errno.h>
#include <string.h>

typedef struct _CContextDefault
{
    CContext*                context;
    struct _CContextDefault* previous;
} CContextDefault;

static CTlsKey gsContextDefaultKey = C_TLS_KEY_INVALID;
static COnce   gsContextDefaultOnce = C_ONCE_INIT;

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
    int                   priority;
    struct _CContextTask* next;
} CContextTask;

struct _CContext
{
    CContextTask*      head;
    CInternalMutex     mutex;
    CInternalCondition condition;
    CWakeup            wakeup;
    bool               closed;
    CThreadId          owner;
    bool               acquired;
};

static void c_context_task_list_free (CContextTask* task)
{
    while (task != NULL) {
        CContextTask* next = task->next;

        c_free (task);
        task = next;
    }
}

CContext* c_context_new (void)
{
    CContext* context = (CContext*)c_malloc (sizeof (*context));

    if (context == NULL) {
        return NULL;
    }
    context->head = NULL;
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
    context->owner = C_THREAD_ID_INVALID;
    context->acquired = false;
    return context;
}

bool c_context_invoke (CContext* context, CContextTaskFunc func, void* userData)
{
    return c_context_invoke_priority (context, 0, func, userData);
}

bool c_context_invoke_priority (CContext* context, int priority, CContextTaskFunc func, void* userData)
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

bool c_context_iteration (CContext* context, bool mayBlock)
{
    CContextTask* task;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    (void)c_wakeup_consume (&context->wakeup);
    if (mayBlock) {
        while (context->head == NULL && !context->closed)
            c_internal_condition_wait (&context->condition, &context->mutex);
    }
    if (context->head == NULL) {
        c_internal_mutex_unlock (&context->mutex);
        return false;
    }
    task = context->head;
    context->head = task->next;
    c_internal_mutex_unlock (&context->mutex);
    task->func (task->userData);
    c_free (task);
    return true;
}

bool c_context_iteration_timeout (CContext* context, uint32_t timeoutMs)
{
    CContextTask* task;
    int           waitResult;
    int64_t       nowUs;
    int64_t       deadlineUs;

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
    c_internal_mutex_lock (&context->mutex);
    (void)c_wakeup_consume (&context->wakeup);
    while (context->head == NULL && !context->closed) {
        int64_t  remainingUs;
        uint32_t remainingMs;

        if (c_time_monotonic_us (&nowUs) != 0) {
            c_internal_mutex_unlock (&context->mutex);
            return false;
        }
        remainingUs = deadlineUs - nowUs;
        if (remainingUs <= 0) {
            c_internal_mutex_unlock (&context->mutex);
            errno = ETIMEDOUT;
            return false;
        }
        remainingMs = remainingUs > (int64_t)UINT32_MAX * 1000 ? UINT32_MAX : (uint32_t)((remainingUs + 999) / 1000);
        waitResult = c_internal_condition_wait_timeout (&context->condition, &context->mutex, remainingMs);
        if (waitResult < 0) {
            c_internal_mutex_unlock (&context->mutex);
            errno = EIO;
            return false;
        }
        if (waitResult == 1 && context->head == NULL && !context->closed)
            continue;
    }
    if (context->head == NULL) {
        c_internal_mutex_unlock (&context->mutex);
        return false;
    }
    task = context->head;
    context->head = task->next;
    c_internal_mutex_unlock (&context->mutex);
    task->func (task->userData);
    c_free (task);
    return true;
}

bool c_context_pending (const CContext* context)
{
    bool result;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock ((CInternalMutex*)&context->mutex);
    result = context->head != NULL;
    c_internal_mutex_unlock ((CInternalMutex*)&context->mutex);
    return result;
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
    CPollFd* pollFds;
    size_t   pollCount;
    size_t   index;
    size_t   readyCount = 0;
    intptr_t wakeupHandle;
    int      result;
    bool     pending;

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
    result = c_poll_wait (pollFds, pollCount, timeoutMs);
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
