#include "async-queue.h"

#include "internal/portability/wait.h"
#include "queue.h"

#include <clib/memory.h>

#include <errno.h>

struct _CAsyncQueue
{
    CQueue*            queue;
    CInternalMutex     mutex;
    CInternalCondition condition;
    bool               closed;
};

CAsyncQueue* c_async_queue_new (CDestroyNotify destroy)
{
    CAsyncQueue* result = (CAsyncQueue*)c_malloc (sizeof (*result));
    if (result == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    result->queue = c_queue_new (destroy);
    if (result->queue == NULL) {
        c_free (result);
        return NULL;
    }
    if (!c_internal_mutex_init (&result->mutex)) {
        c_queue_free (result->queue);
        c_free (result);
        errno = EAGAIN;
        return NULL;
    }
    if (!c_internal_condition_init (&result->condition)) {
        c_internal_mutex_destroy (&result->mutex);
        c_queue_free (result->queue);
        c_free (result);
        errno = EAGAIN;
        return NULL;
    }
    result->closed = false;
    return result;
}

void c_async_queue_free (CAsyncQueue* queue)
{
    if (queue != NULL) {
        c_internal_mutex_lock (&queue->mutex);
        c_queue_free (queue->queue);
        c_internal_mutex_unlock (&queue->mutex);
        c_internal_condition_destroy (&queue->condition);
        c_internal_mutex_destroy (&queue->mutex);
        c_free (queue);
    }
}

int c_async_queue_push (CAsyncQueue* queue, void* value)
{
    int result;
    if (queue == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&queue->mutex);
    if (queue->closed) {
        errno = EPIPE;
        result = -1;
    } else {
        result = c_queue_push_back (queue->queue, value);
        if (result == 0)
            c_internal_condition_notify_all (&queue->condition);
    }
    c_internal_mutex_unlock (&queue->mutex);
    return result;
}

bool c_async_queue_try_pop (CAsyncQueue* queue, void** value)
{
    bool  result;
    void* item;
    if (queue == NULL || value == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&queue->mutex);
    if (c_queue_is_empty (queue->queue)) {
        c_internal_mutex_unlock (&queue->mutex);
        return false;
    }
    item = c_queue_pop_front (queue->queue);
    c_internal_mutex_unlock (&queue->mutex);
    *value = item;
    result = true;
    return result;
}

bool c_async_queue_pop (CAsyncQueue* queue, void** value)
{
    if (queue == NULL || value == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&queue->mutex);
    while (c_queue_is_empty (queue->queue) && !queue->closed)
        c_internal_condition_wait (&queue->condition, &queue->mutex);
    if (c_queue_is_empty (queue->queue)) {
        c_internal_mutex_unlock (&queue->mutex);
        return false;
    }
    *value = c_queue_pop_front (queue->queue);
    c_internal_mutex_unlock (&queue->mutex);
    return true;
}

bool c_async_queue_pop_timeout (CAsyncQueue* queue, void** value, uint32_t timeoutMs)
{
    int waitResult;
    if (queue == NULL || value == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&queue->mutex);
    while (c_queue_is_empty (queue->queue) && !queue->closed) {
        if (timeoutMs == 0) {
            c_internal_mutex_unlock (&queue->mutex);
            errno = ETIMEDOUT;
            return false;
        }
        waitResult = c_internal_condition_wait_timeout (&queue->condition, &queue->mutex, timeoutMs);
        if (waitResult < 0) {
            c_internal_mutex_unlock (&queue->mutex);
            errno = EIO;
            return false;
        }
        if (waitResult == 1 && c_queue_is_empty (queue->queue) && !queue->closed) {
            c_internal_mutex_unlock (&queue->mutex);
            errno = ETIMEDOUT;
            return false;
        }
    }
    if (c_queue_is_empty (queue->queue)) {
        c_internal_mutex_unlock (&queue->mutex);
        return false;
    }
    *value = c_queue_pop_front (queue->queue);
    c_internal_mutex_unlock (&queue->mutex);
    return true;
}

bool c_async_queue_close (CAsyncQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&queue->mutex);
    if (queue->closed) {
        c_internal_mutex_unlock (&queue->mutex);
        return false;
    }
    queue->closed = true;
    c_internal_condition_notify_all (&queue->condition);
    c_internal_mutex_unlock (&queue->mutex);
    return true;
}

bool c_async_queue_is_closed (const CAsyncQueue* queue)
{
    bool result;
    if (queue == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock ((CInternalMutex*)&queue->mutex);
    result = queue->closed;
    c_internal_mutex_unlock ((CInternalMutex*)&queue->mutex);
    return result;
}

size_t c_async_queue_length (const CAsyncQueue* queue)
{
    size_t result;
    if (queue == NULL) {
        errno = EINVAL;
        return 0;
    }
    c_internal_mutex_lock ((CInternalMutex*)&queue->mutex);
    result = c_queue_size (queue->queue);
    c_internal_mutex_unlock ((CInternalMutex*)&queue->mutex);
    return result;
}
