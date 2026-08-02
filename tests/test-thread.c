#include <clib/thread.h>

#include <assert.h>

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

int main (void)
{
    ThreadData data;

    data.mainThread = c_thread_self ();
    data.workerThread = C_THREAD_ID_INVALID;
    assert (data.mainThread != C_THREAD_ID_INVALID);
    assert (c_thread_equal (data.mainThread, data.mainThread));
    {
        CThread* thread = c_thread_new (worker, &data);
        assert (thread != NULL);
        assert (!c_thread_free (thread));
        assert (c_thread_join (thread));
        assert (!c_thread_join (thread));
        assert (c_thread_free (thread));
    }
    assert (data.workerThread != C_THREAD_ID_INVALID);
    assert (!c_thread_equal (data.mainThread, data.workerThread));
    return 0;
}
