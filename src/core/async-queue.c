#include "async-queue.h"

#include "internal/portability/atomic.h"
#include "internal/portability/cpu.h"
#include "queue.h"
#include "spin-lock.h"

#include <clib/memory.h>

#include <errno.h>

struct _CAsyncQueue
{
    CQueue*               queue;
    CSpinLock             lock;
    CInternalAtomicUint32 closed;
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
    c_spin_lock_init (&result->lock);
    c_internal_atomic_uint32_init (&result->closed, 0);
    return result;
}

void c_async_queue_free (CAsyncQueue* queue)
{
    if (queue != NULL) {
        c_spin_lock_lock (&queue->lock);
        c_queue_free (queue->queue);
        c_spin_lock_unlock (&queue->lock);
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
    c_spin_lock_lock (&queue->lock);
    if (c_internal_atomic_uint32_load (&queue->closed) != 0) {
        errno = EPIPE;
        result = -1;
    } else {
        result = c_queue_push_back (queue->queue, value);
    }
    c_spin_lock_unlock (&queue->lock);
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
    c_spin_lock_lock (&queue->lock);
    if (c_queue_is_empty (queue->queue)) {
        c_spin_lock_unlock (&queue->lock);
        return false;
    }
    item = c_queue_pop_front (queue->queue);
    c_spin_lock_unlock (&queue->lock);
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
    while (!c_async_queue_try_pop (queue, value)) {
        if (c_internal_atomic_uint32_load (&queue->closed) != 0)
            return false;
        c_internal_cpu_relax ();
    }
    return true;
}

bool c_async_queue_close (CAsyncQueue* queue)
{
    uint32_t expected = 0;
    if (queue == NULL) {
        errno = EINVAL;
        return false;
    }
    c_spin_lock_lock (&queue->lock);
    if (!c_internal_atomic_uint32_compare_exchange (&queue->closed, &expected, 1)) {
        c_spin_lock_unlock (&queue->lock);
        return false;
    }
    c_spin_lock_unlock (&queue->lock);
    return true;
}

bool c_async_queue_is_closed (const CAsyncQueue* queue)
{
    if (queue == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_internal_atomic_uint32_load (&queue->closed) != 0;
}

size_t c_async_queue_length (const CAsyncQueue* queue)
{
    size_t result;
    if (queue == NULL) {
        errno = EINVAL;
        return 0;
    }
    c_spin_lock_lock ((CSpinLock*)&queue->lock);
    result = c_queue_size (queue->queue);
    c_spin_lock_unlock ((CSpinLock*)&queue->lock);
    return result;
}
