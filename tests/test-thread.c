#include <clib/async-queue.h>
#include <clib/thread.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

typedef struct
{
    CThreadId mainThread;
    CThreadId workerThread;
    CThread*  currentThread;
    const char* currentName;
} ThreadData;

static void worker (void* argument)
{
    ThreadData* data = (ThreadData*)argument;
    data->workerThread = c_thread_self ();
    data->currentThread = c_thread_get_current ();
    data->currentName = c_thread_get_name (data->currentThread);
    assert (data->workerThread != C_THREAD_ID_INVALID);
    assert (!c_thread_equal (data->mainThread, data->workerThread));
    assert (data->currentThread != NULL);
    assert (data->currentName != NULL);
}

static void blocking_worker (void* argument)
{
    CAsyncQueue* queue = (CAsyncQueue*)argument;
    void*        task;
    assert (c_async_queue_pop (queue, &task));
}

static void private_destroy (void* data)
{
    int* count = (int*)data;

    ++*count;
}

int main (void)
{
    ThreadData data;
    CThreadPrivate privateKey;
    int            privateDestroyCount = 0;

    data.mainThread = c_thread_self ();
    data.workerThread = C_THREAD_ID_INVALID;
    data.currentThread = NULL;
    data.currentName = NULL;
    assert (data.mainThread != C_THREAD_ID_INVALID);
    assert (c_thread_equal (data.mainThread, data.mainThread));
    assert (c_thread_get_current () == NULL);
    assert (c_thread_private_init (&privateKey, private_destroy));
    assert (c_thread_private_get (&privateKey) == NULL);
    assert (c_thread_private_set (&privateKey, &privateDestroyCount));
    assert (c_thread_private_get (&privateKey) == &privateDestroyCount);
    assert (c_thread_private_replace (&privateKey, NULL));
    assert (privateDestroyCount == 1 && c_thread_private_get (&privateKey) == NULL);
    c_thread_yield ();
    {
        CThread* thread = c_thread_new_named ("worker-thread", worker, &data);
        assert (thread != NULL);
        assert (strcmp (c_thread_get_name (thread), "worker-thread") == 0);
        assert (c_thread_ref (thread) == thread);
        assert (!c_thread_free (thread));
        assert (c_thread_join (thread));
        assert (!c_thread_join (thread));
        assert (strcmp (data.currentName, "worker-thread") == 0);
        assert (c_thread_free (thread));
        c_thread_unref (thread);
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
    assert (c_thread_private_clear (&privateKey));
    return 0;
}
