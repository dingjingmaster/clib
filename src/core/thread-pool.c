#include "thread-pool.h"

#include "async-queue.h"
#include "thread.h"

#include <clib/memory.h>

#include <errno.h>

struct _CThreadPool
{
    CAsyncQueue*    queue;
    CThread**       threads;
    size_t          started;
    CThreadPoolFunc func;
    void*           userData;
    bool            joined;
};

static void c_thread_pool_worker (void* userData)
{
    CThreadPool* pool = (CThreadPool*)userData;
    void*        task;
    while (c_async_queue_pop (pool->queue, &task))
        pool->func (task, pool->userData);
}

CThreadPool* c_thread_pool_new (size_t threadCount, CThreadPoolFunc func, void* userData)
{
    CThreadPool* pool;
    size_t       index;
    if (threadCount == 0 || func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    pool = (CThreadPool*)c_calloc (1, sizeof (*pool));
    if (pool == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    pool->queue = c_async_queue_new (NULL);
    pool->threads = (CThread**)c_calloc_array (threadCount, sizeof (*pool->threads));
    if (pool->queue == NULL || pool->threads == NULL) {
        c_async_queue_free (pool->queue);
        c_free (pool->threads);
        c_free (pool);
        errno = ENOMEM;
        return NULL;
    }
    pool->func = func;
    pool->userData = userData;
    for (index = 0; index < threadCount; ++index) {
        pool->threads[index] = c_thread_new (c_thread_pool_worker, pool);
        if (pool->threads[index] == NULL)
            break;
        ++pool->started;
    }
    if (pool->started != threadCount) {
        c_thread_pool_close (pool);
        c_thread_pool_join (pool);
        c_thread_pool_free (pool);
        errno = EAGAIN;
        return NULL;
    }
    return pool;
}

int c_thread_pool_push (CThreadPool* pool, void* task)
{
    if (pool == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_async_queue_push (pool->queue, task);
}

size_t c_thread_pool_pending (const CThreadPool* pool)
{
    if (pool == NULL) {
        errno = EINVAL;
        return 0;
    }
    return c_async_queue_length (pool->queue);
}

int c_thread_pool_cancel_pending (CThreadPool* pool, CThreadPoolFunc cancelFunc, void* userData, size_t* cancelled)
{
    size_t count = 0;
    void*  task;

    if (pool == NULL || cancelFunc == NULL || cancelled == NULL) {
        errno = EINVAL;
        return -1;
    }
    while (c_async_queue_try_pop (pool->queue, &task)) {
        cancelFunc (task, userData);
        ++count;
    }
    *cancelled = count;
    return 0;
}

bool c_thread_pool_close (CThreadPool* pool)
{
    if (pool == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_async_queue_close (pool->queue);
}

bool c_thread_pool_join (CThreadPool* pool)
{
    size_t index;
    bool   result = true;
    if (pool == NULL) {
        errno = EINVAL;
        return false;
    }
    if (pool->joined) {
        errno = EALREADY;
        return false;
    }
    c_thread_pool_close (pool);
    for (index = 0; index < pool->started; ++index) {
        if (!c_thread_join (pool->threads[index]))
            result = false;
    }
    if (result)
        pool->joined = true;
    return result;
}

bool c_thread_pool_free (CThreadPool* pool)
{
    size_t index;
    if (pool == NULL)
        return true;
    if (!pool->joined) {
        errno = EBUSY;
        return false;
    }
    for (index = 0; index < pool->started; ++index)
        c_thread_free (pool->threads[index]);
    c_async_queue_free (pool->queue);
    c_free (pool->threads);
    c_free (pool);
    return true;
}
