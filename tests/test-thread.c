#include <clib/async-queue.h>
#include <clib/thread.h>

#include <assert.h>
#include <errno.h>

typedef struct
{
    CThreadId mainThread;
    CThreadId workerThread;
} ThreadData;

static void worker (void* argument)
{
    ThreadData* data = (ThreadData*)argument;
    data->workerThread = c_thread_self ();
    assert (data->workerThread != C_THREAD_ID_INVALID);
    assert (!c_thread_equal (data->mainThread, data->workerThread));
}

static void blocking_worker (void* argument)
{
    CAsyncQueue* queue = (CAsyncQueue*)argument;
    void*        task;
    assert (c_async_queue_pop (queue, &task));
}

int main (void)
{
    ThreadData data;

    data.mainThread = c_thread_self ();
    data.workerThread = C_THREAD_ID_INVALID;
    assert (data.mainThread != C_THREAD_ID_INVALID);
    assert (c_thread_equal (data.mainThread, data.mainThread));
    c_thread_yield ();
    {
        CThread* thread = c_thread_new (worker, &data);
        assert (thread != NULL);
        assert (!c_thread_free (thread));
        assert (c_thread_join (thread));
        assert (!c_thread_join (thread));
        assert (c_thread_free (thread));
    }
    {
        CAsyncQueue* queue = c_async_queue_new (NULL);
        CThread*     thread;
        assert (queue != NULL);
        thread = c_thread_new (blocking_worker, queue);
        assert (thread != NULL);
        assert (!c_thread_free (thread));
        assert (c_thread_join_timeout (thread, 0) == -1 && errno == ETIMEDOUT);
        assert (c_async_queue_push (queue, (void*)1) == 0);
        assert (c_thread_join (thread));
        assert (!c_thread_join (thread));
        assert (c_thread_free (thread));
        c_async_queue_free (queue);
    }
    {
        CAsyncQueue* queue = c_async_queue_new (NULL);
        CThread*     thread;
        assert (queue != NULL);
        thread = c_thread_new (blocking_worker, queue);
        assert (thread != NULL);
        assert (c_async_queue_push (queue, (void*)1) == 0);
        assert (c_thread_join_timeout (thread, 1000) == 0);
        assert (c_thread_join_timeout (thread, 0) == -1 && errno == EALREADY);
        assert (c_thread_free (thread));
        c_async_queue_free (queue);
    }
    assert (data.workerThread != C_THREAD_ID_INVALID);
    assert (!c_thread_equal (data.mainThread, data.workerThread));
    return 0;
}
