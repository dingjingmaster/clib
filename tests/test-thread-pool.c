#include <clib/async-queue.h>
#include <clib/spin-lock.h>
#include <clib/thread-pool.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>

typedef struct
{
    CSpinLock lock;
    uint32_t  count;
} Counter;

static void count_task (void* task, void* userData)
{
    Counter* counter = (Counter*)userData;
    (void)task;
    c_spin_lock_lock (&counter->lock);
    ++counter->count;
    c_spin_lock_unlock (&counter->lock);
}

typedef struct
{
    CAsyncQueue* started;
    CAsyncQueue* release;
} BlockingPoolData;

static void blocking_task (void* task, void* userData)
{
    BlockingPoolData* data = (BlockingPoolData*)userData;
    void*             value;
    (void)task;
    assert (c_async_queue_push (data->started, NULL) == 0);
    assert (c_async_queue_pop (data->release, &value));
}

static void cancel_task (void* task, void* userData)
{
    uint32_t* count = (uint32_t*)userData;
    (void)task;
    ++*count;
}

int main (void)
{
    CThreadPool* pool;
    Counter      counter = {0};
    uint32_t     tasks[100];
    uint32_t     index;

    c_spin_lock_init (&counter.lock);
    pool = c_thread_pool_new (2, count_task, &counter);
    assert (pool != NULL);
    assert (!c_thread_pool_free (pool));
    for (index = 0; index < 100; ++index) {
        tasks[index] = index;
        assert (c_thread_pool_push (pool, &tasks[index]) == 0);
    }
    assert (c_thread_pool_close (pool));
    assert (!c_thread_pool_close (pool));
    errno = 0;
    assert (c_thread_pool_push (pool, NULL) == -1);
    assert (errno == EPIPE);
    assert (c_thread_pool_join (pool));
    assert (counter.count == 100);
    assert (!c_thread_pool_join (pool));
    assert (c_thread_pool_free (pool));

    {
        CThreadPool*     blockingPool;
        CAsyncQueue*     started = c_async_queue_new (NULL);
        CAsyncQueue*     release = c_async_queue_new (NULL);
        BlockingPoolData blockingData = {started, release};
        uint32_t         cancelledByCallback = 0;
        size_t           cancelled = 0;
        void*            signal;
        uint32_t         pendingTasks[3] = {1, 2, 3};

        assert (started != NULL && release != NULL);
        blockingPool = c_thread_pool_new (1, blocking_task, &blockingData);
        assert (blockingPool != NULL);
        assert (c_thread_pool_push (blockingPool, &pendingTasks[0]) == 0);
        assert (c_async_queue_pop_timeout (started, &signal, 1000));
        assert (c_thread_pool_push (blockingPool, &pendingTasks[1]) == 0);
        assert (c_thread_pool_push (blockingPool, &pendingTasks[2]) == 0);
        assert (c_thread_pool_pending (blockingPool) == 2);
        assert (c_thread_pool_cancel_pending (blockingPool, cancel_task, &cancelledByCallback, &cancelled) == 0);
        assert (cancelled == 2 && cancelledByCallback == 2);
        assert (c_thread_pool_pending (blockingPool) == 0);
        assert (c_async_queue_push (release, NULL) == 0);
        assert (c_thread_pool_close (blockingPool));
        assert (c_thread_pool_join (blockingPool));
        assert (c_thread_pool_free (blockingPool));
        c_async_queue_free (started);
        c_async_queue_free (release);
    }
    {
        CThreadPool*     joinPool;
        CAsyncQueue*     started = c_async_queue_new (NULL);
        CAsyncQueue*     release = c_async_queue_new (NULL);
        BlockingPoolData joinData = {started, release};
        void*            signal;

        assert (started != NULL && release != NULL);
        joinPool = c_thread_pool_new (1, blocking_task, &joinData);
        assert (joinPool != NULL);
        assert (c_thread_pool_push (joinPool, NULL) == 0);
        assert (c_async_queue_pop_timeout (started, &signal, 1000));
        errno = 0;
        assert (c_thread_pool_join_timeout (joinPool, 0) == -1 && errno == ETIMEDOUT);
        assert (c_async_queue_push (release, NULL) == 0);
        assert (c_thread_pool_join_timeout (joinPool, 1000) == 0);
        assert (c_thread_pool_free (joinPool));
        c_async_queue_free (started);
        c_async_queue_free (release);
    }
    return 0;
}
