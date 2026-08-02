#include "thread-pool.h"

#include "internal/portability/wait.h"
#include "queue.h"
#include "thread.h"

#include <clib/memory.h>
#include <clib/time.h>

#include <errno.h>

typedef struct _CThreadPoolTask
{
    void* task;
    int   priority;
} CThreadPoolTask;

struct _CThreadPool
{
    CQueue*            queue;
    CInternalMutex     mutex;
    CInternalCondition condition;
    bool               closed;
    CThread**          threads;
    bool*              threadJoined;
    size_t             started;
    CThreadPoolFunc    func;
    void*              userData;
    bool               joined;
};

static void c_thread_pool_task_free (void* userData)
{
    c_free (userData);
}

static CThreadPoolTask* c_thread_pool_task_new (int priority, void* task)
{
    CThreadPoolTask* item = (CThreadPoolTask*)c_malloc (sizeof (*item));
    if (item == NULL)
        return NULL;
    item->task = task;
    item->priority = priority;
    return item;
}

static void c_thread_pool_worker (void* userData)
{
    CThreadPool*     pool = (CThreadPool*)userData;
    CThreadPoolTask* item;

    for (;;) {
        c_internal_mutex_lock (&pool->mutex);
        while (c_queue_is_empty (pool->queue) && !pool->closed)
            c_internal_condition_wait (&pool->condition, &pool->mutex);
        if (c_queue_is_empty (pool->queue)) {
            c_internal_mutex_unlock (&pool->mutex);
            return;
        }
        item = (CThreadPoolTask*)c_queue_pop_front (pool->queue);
        c_internal_mutex_unlock (&pool->mutex);
        pool->func (item->task, pool->userData);
        c_free (item);
    }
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
    pool->queue = c_queue_new (c_thread_pool_task_free);
    pool->threads = (CThread**)c_calloc_array (threadCount, sizeof (*pool->threads));
    pool->threadJoined = (bool*)c_calloc_array (threadCount, sizeof (*pool->threadJoined));
    if (pool->queue == NULL || pool->threads == NULL || pool->threadJoined == NULL) {
        c_queue_free (pool->queue);
        c_free (pool->threads);
        c_free (pool->threadJoined);
        c_free (pool);
        errno = ENOMEM;
        return NULL;
    }
    if (!c_internal_mutex_init (&pool->mutex)) {
        c_queue_free (pool->queue);
        c_free (pool->threads);
        c_free (pool->threadJoined);
        c_free (pool);
        errno = EAGAIN;
        return NULL;
    }
    if (!c_internal_condition_init (&pool->condition)) {
        c_internal_mutex_destroy (&pool->mutex);
        c_queue_free (pool->queue);
        c_free (pool->threads);
        c_free (pool->threadJoined);
        c_free (pool);
        errno = EAGAIN;
        return NULL;
    }
    pool->closed = false;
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
    return c_thread_pool_push_priority (pool, 0, task);
}

int c_thread_pool_push_priority (CThreadPool* pool, int priority, void* task)
{
    CThreadPoolTask* item;
    size_t           index;
    size_t           size;

    if (pool == NULL) {
        errno = EINVAL;
        return -1;
    }
    item = c_thread_pool_task_new (priority, task);
    if (item == NULL) {
        errno = ENOMEM;
        return -1;
    }
    c_internal_mutex_lock (&pool->mutex);
    if (pool->closed) {
        c_internal_mutex_unlock (&pool->mutex);
        c_free (item);
        errno = EPIPE;
        return -1;
    }
    size = c_queue_size (pool->queue);
    for (index = 0; index < size; ++index) {
        CThreadPoolTask* current = (CThreadPoolTask*)c_queue_peek_at (pool->queue, index);
        if (current->priority > priority)
            break;
    }
    if (c_queue_push_at (pool->queue, index, item) != 0) {
        c_internal_mutex_unlock (&pool->mutex);
        c_free (item);
        return -1;
    }
    c_internal_condition_notify_all (&pool->condition);
    c_internal_mutex_unlock (&pool->mutex);
    return 0;
}

size_t c_thread_pool_pending (const CThreadPool* pool)
{
    if (pool == NULL) {
        errno = EINVAL;
        return 0;
    }
    c_internal_mutex_lock ((CInternalMutex*)&pool->mutex);
    size_t result = c_queue_size (pool->queue);
    c_internal_mutex_unlock ((CInternalMutex*)&pool->mutex);
    return result;
}

int c_thread_pool_cancel_pending (CThreadPool* pool, CThreadPoolFunc cancelFunc, void* userData, size_t* cancelled)
{
    size_t           count = 0;
    CThreadPoolTask* item;

    if (pool == NULL || cancelFunc == NULL || cancelled == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&pool->mutex);
    while (!c_queue_is_empty (pool->queue)) {
        item = (CThreadPoolTask*)c_queue_pop_front (pool->queue);
        c_internal_mutex_unlock (&pool->mutex);
        cancelFunc (item->task, userData);
        c_free (item);
        ++count;
        c_internal_mutex_lock (&pool->mutex);
    }
    c_internal_mutex_unlock (&pool->mutex);
    *cancelled = count;
    return 0;
}

bool c_thread_pool_close (CThreadPool* pool)
{
    if (pool == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_mutex_lock (&pool->mutex);
    if (pool->closed) {
        c_internal_mutex_unlock (&pool->mutex);
        return false;
    }
    pool->closed = true;
    c_internal_condition_notify_all (&pool->condition);
    c_internal_mutex_unlock (&pool->mutex);
    return true;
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
    c_internal_mutex_lock (&pool->mutex);
    c_queue_free (pool->queue);
    c_internal_mutex_unlock (&pool->mutex);
    c_internal_condition_destroy (&pool->condition);
    c_internal_mutex_destroy (&pool->mutex);
    c_free (pool->threads);
    c_free (pool->threadJoined);
    c_free (pool);
    return true;
}
