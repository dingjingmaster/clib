#include "thread-pool.h"

#include "async-queue.h"
#include "thread.h"

#include <clib/memory.h>
#include <clib/time.h>

#include <errno.h>

struct _CThreadPool
{
    CAsyncQueue*    queue;
    CThread**       threads;
    bool*           threadJoined;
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
    pool->threadJoined = (bool*)c_calloc_array (threadCount, sizeof (*pool->threadJoined));
    if (pool->queue == NULL || pool->threads == NULL || pool->threadJoined == NULL) {
        c_async_queue_free (pool->queue);
        c_free (pool->threads);
        c_free (pool->threadJoined);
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
        if (!pool->threadJoined[index] && c_thread_join (pool->threads[index]))
            pool->threadJoined[index] = true;
        else if (!pool->threadJoined[index])
            result = false;
    }
    if (result)
        pool->joined = true;
    return result;
}

int c_thread_pool_join_timeout (CThreadPool* pool, uint32_t timeoutMs)
{
    int64_t  start;
    int64_t  now;
    int64_t  deadline;
    int64_t  remaining;
    uint32_t remainingMs;
    size_t   index;

    if (pool == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (pool->joined) {
        errno = EALREADY;
        return -1;
    }
    c_thread_pool_close (pool);
    if (c_time_monotonic_us (&start) != 0)
        return -1;
    deadline = start + (int64_t)timeoutMs * 1000;
    for (index = 0; index < pool->started; ++index) {
        if (pool->threadJoined[index])
            continue;
        if (c_time_monotonic_us (&now) != 0)
            return -1;
        if (timeoutMs != 0 && now >= deadline) {
            errno = ETIMEDOUT;
            return -1;
        }
        if (timeoutMs == 0) {
            remainingMs = 0;
        } else {
            remaining = deadline - now;
            remainingMs = (uint32_t)((remaining + 999) / 1000);
        }
        if (c_thread_join_timeout (pool->threads[index], remainingMs) != 0)
            return -1;
        pool->threadJoined[index] = true;
    }
    pool->joined = true;
    return 0;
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
    c_free (pool->threadJoined);
    c_free (pool);
    return true;
}
