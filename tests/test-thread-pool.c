#include <clib/async-queue.h>
#include <clib/quark.h>
#include <clib/spin-lock.h>
#include <clib/thread-pool.h>
#include <clib/thread.h>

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

static int result_task (void* task, void* userData, CError** error)
{
    CErrorDomain domain;

    (void)userData;
    if (*(int*)task != 2)
        return 0;
    domain = c_quark_from_static_string ("clib-test-thread-pool-error");
    assert (c_error_set (error, domain, 7, "test task failed") == 0);
    return -1;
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

typedef struct _CancelOrder
{
    int    values[3];
    size_t count;
} CancelOrder;

typedef struct
{
    CThreadPool* pool;
    CAsyncQueue* started;
    uint32_t*    tasks;
    size_t       taskCount;
    size_t       pushed;
} PushCloseData;

typedef struct
{
    CThreadPool* pool;
    CancelOrder* order;
    size_t       cancelled;
} CancelRequest;

static void cancel_order_task (void* task, void* userData)
{
    CancelOrder* order = (CancelOrder*)userData;

    order->values[order->count++] = *(int*)task;
}

static void push_close_worker (void* userData)
{
    PushCloseData* data = (PushCloseData*)userData;
    size_t         index;

    assert (c_async_queue_push (data->started, NULL) == 0);
    for (index = 0; index < data->taskCount; ++index) {
        if (c_thread_pool_push (data->pool, &data->tasks[index]) == 0)
            ++data->pushed;
    }
}

static void cancel_pending_worker (void* userData)
{
    CancelRequest* request = (CancelRequest*)userData;

    assert (c_thread_pool_cancel_pending (request->pool, cancel_order_task, request->order, &request->cancelled) == 0);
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
        CThreadPool*  pushPool;
        CAsyncQueue*  started = c_async_queue_new (NULL);
        PushCloseData pushData;
        CThread*      pushThread;
        void*         signal;

        assert (started != NULL);
        pushPool = c_thread_pool_new (2, count_task, &counter);
        assert (pushPool != NULL);
        pushData.pool = pushPool;
        pushData.started = started;
        pushData.tasks = tasks;
        pushData.taskCount = 100;
        pushData.pushed = 0;
        pushThread = c_thread_new (push_close_worker, &pushData);
        assert (pushThread != NULL);
        assert (c_async_queue_pop_timeout (started, &signal, 1000));
        assert (c_thread_pool_close (pushPool));
        assert (c_thread_join (pushThread));
        assert (c_thread_free (pushThread));
        assert (c_thread_pool_join (pushPool));
        assert (counter.count == 100 + pushData.pushed);
        assert (c_thread_pool_free (pushPool));
        c_async_queue_free (started);
    }

    {
        CThreadPool*     blockingPool;
        CAsyncQueue*     started = c_async_queue_new (NULL);
        CAsyncQueue*     release = c_async_queue_new (NULL);
        BlockingPoolData blockingData = {started, release};
        size_t           cancelled = 0;
        void*            signal;
        CThread*         cancelThread;
        CancelRequest    cancelRequest;
        uint32_t         pendingTasks[3] = {1, 2, 3};
        CancelOrder      order = {{0, 0, 0}, 0};

        assert (started != NULL && release != NULL);
        blockingPool = c_thread_pool_new (1, blocking_task, &blockingData);
        assert (blockingPool != NULL);
        assert (c_thread_pool_push (blockingPool, &pendingTasks[0]) == 0);
        assert (c_async_queue_pop_timeout (started, &signal, 1000));
        assert (c_thread_pool_push_priority (blockingPool, 10, &pendingTasks[1]) == 0);
        assert (c_thread_pool_push_priority (blockingPool, -10, &pendingTasks[2]) == 0);
        assert (c_thread_pool_push_priority (blockingPool, 0, &pendingTasks[0]) == 0);
        assert (c_thread_pool_pending (blockingPool) == 3);
        cancelRequest.pool = blockingPool;
        cancelRequest.order = &order;
        cancelRequest.cancelled = 0;
        cancelThread = c_thread_new (cancel_pending_worker, &cancelRequest);
        assert (cancelThread != NULL);
        assert (c_thread_join (cancelThread));
        assert (c_thread_free (cancelThread));
        cancelled = cancelRequest.cancelled;
        assert (cancelled == 3 && order.count == 3);
        assert (order.values[0] == 3 && order.values[1] == 1 && order.values[2] == 2);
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
    {
        CThreadPool* resultPool;
        CError*      error = NULL;
        CError*      secondError = NULL;
        int          resultTasks[2] = {1, 2};

        resultPool = c_thread_pool_new_with_result (1, result_task, NULL);
        assert (resultPool != NULL);
        errno = 0;
        assert (c_thread_pool_get_failure (resultPool, &error) == -1 && errno == EBUSY);
        assert (c_thread_pool_push (resultPool, &resultTasks[0]) == 0);
        assert (c_thread_pool_push (resultPool, &resultTasks[1]) == 0);
        assert (c_thread_pool_join (resultPool));
        assert (c_thread_pool_get_failure (resultPool, &error) == 1);
        assert (c_error_matches (error, c_quark_from_static_string ("clib-test-thread-pool-error"), 7));
        assert (c_thread_pool_get_failure (resultPool, &secondError) == 1);
        assert (c_error_matches (secondError, c_quark_from_static_string ("clib-test-thread-pool-error"), 7));
        c_error_free (error);
        c_error_free (secondError);
        assert (c_thread_pool_free (resultPool));

        resultPool = c_thread_pool_new_with_result (1, result_task, NULL);
        assert (resultPool != NULL);
        assert (c_thread_pool_push (resultPool, &resultTasks[0]) == 0);
        assert (c_thread_pool_join (resultPool));
        error = NULL;
        assert (c_thread_pool_get_failure (resultPool, &error) == 0 && error == NULL);
        assert (c_thread_pool_free (resultPool));
    }
    return 0;
}
