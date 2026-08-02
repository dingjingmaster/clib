#include <clib/thread.h>

#include <assert.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct
{
    CThreadId mainThread;
    CThreadId workerThread;
} ThreadData;

#ifdef _WIN32
static DWORD WINAPI worker (void* argument)
#else
static void* worker (void* argument)
#endif
{
    ThreadData* data = (ThreadData*)argument;
    data->workerThread = c_thread_self ();
    assert (data->workerThread != C_THREAD_ID_INVALID);
    assert (!c_thread_equal (data->mainThread, data->workerThread));
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

int main (void)
{
    ThreadData data;

    data.mainThread = c_thread_self ();
    data.workerThread = C_THREAD_ID_INVALID;
    assert (data.mainThread != C_THREAD_ID_INVALID);
    assert (c_thread_equal (data.mainThread, data.mainThread));
#ifdef _WIN32
    {
        HANDLE thread = CreateThread (NULL, 0, worker, &data, 0, NULL);
        assert (thread != NULL);
        assert (WaitForSingleObject (thread, INFINITE) == WAIT_OBJECT_0);
        assert (CloseHandle (thread) != 0);
    }
#else
    {
        pthread_t thread;
        assert (pthread_create (&thread, NULL, worker, &data) == 0);
        assert (pthread_join (thread, NULL) == 0);
    }
#endif
    assert (data.workerThread != C_THREAD_ID_INVALID);
    assert (!c_thread_equal (data.mainThread, data.workerThread));
    return 0;
}
