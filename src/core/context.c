#include "context.h"

#include "internal/portability/wait.h"

#include <clib/memory.h>
#include <clib/wakeup.h>

#include <errno.h>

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

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&context->mutex);
    (void)c_wakeup_consume (&context->wakeup);
    while (context->head == NULL && !context->closed) {
        if (timeoutMs == 0) {
            c_internal_mutex_unlock (&context->mutex);
            errno = ETIMEDOUT;
            return false;
        }
        waitResult = c_internal_condition_wait_timeout (&context->condition, &context->mutex, timeoutMs);
        if (waitResult < 0) {
            c_internal_mutex_unlock (&context->mutex);
            errno = EIO;
            return false;
        }
        if (waitResult == 1 && context->head == NULL && !context->closed) {
            c_internal_mutex_unlock (&context->mutex);
            errno = ETIMEDOUT;
            return false;
        }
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

bool c_context_free (CContext* context)
{
    if (context == NULL) {
        return true;
    }
    c_internal_mutex_lock (&context->mutex);
    if (!context->closed) {
        context->closed = true;
        c_internal_condition_notify_all (&context->condition);
    }
    c_context_task_list_free (context->head);
    context->head = NULL;
    c_internal_mutex_unlock (&context->mutex);
    c_internal_condition_destroy (&context->condition);
    c_internal_mutex_destroy (&context->mutex);
    c_wakeup_clear (&context->wakeup);
    c_free (context);
    return true;
}
