#include "context.h"

#include "async-queue.h"

#include <clib/memory.h>

#include <errno.h>

typedef struct
{
    CContextTaskFunc func;
    void*            userData;
} CContextTask;

struct _CContext
{
    CAsyncQueue* queue;
};

static void c_context_task_free (void* value)
{
    c_free (value);
}

CContext* c_context_new (void)
{
    CContext* context = (CContext*)c_malloc (sizeof (*context));

    if (context == NULL) {
        return NULL;
    }
    context->queue = c_async_queue_new (c_context_task_free);
    if (context->queue == NULL) {
        c_free (context);
        return NULL;
    }
    return context;
}

bool c_context_invoke (CContext* context, CContextTaskFunc func, void* userData)
{
    CContextTask* task;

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
    if (c_async_queue_push (context->queue, task) != 0) {
        c_free (task);
        return false;
    }
    return true;
}

bool c_context_iteration (CContext* context, bool mayBlock)
{
    CContextTask* task;
    void*         value = NULL;

    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    if (mayBlock) {
        if (!c_async_queue_pop (context->queue, &value)) {
            return false;
        }
    } else if (!c_async_queue_try_pop (context->queue, &value)) {
        return false;
    }
    task = (CContextTask*)value;
    task->func (task->userData);
    c_free (task);
    return true;
}

bool c_context_pending (const CContext* context)
{
    if (context == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_async_queue_length (context->queue) != 0;
}

bool c_context_free (CContext* context)
{
    if (context == NULL) {
        return true;
    }
    (void)c_async_queue_close (context->queue);
    c_async_queue_free (context->queue);
    c_free (context);
    return true;
}
