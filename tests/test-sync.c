#include <clib/cond.h>
#include <clib/mutex.h>
#include <clib/rec-mutex.h>
#include <clib/rw-lock.h>

#include <assert.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct
{
    CMutex*   mutex;
    uint32_t* value;
} WorkerData;

static void increment (WorkerData* data)
{
    uint32_t index;
    for (index = 0; index < 10000; ++index) {
        c_mutex_lock (data->mutex);
        ++*data->value;
        c_mutex_unlock (data->mutex);
    }
}

#ifdef _WIN32
static DWORD WINAPI worker (void* argument)
{
    increment ((WorkerData*)argument);
    return 0;
}
#else
static void* worker (void* argument)
{
    increment ((WorkerData*)argument);
    return NULL;
}
#endif

int main (void)
{
    CCond     condition = {0};
    CMutex    mutex = {0};
    CRecMutex recursive = {0};
    CRWLock   rwLock = {0};
    uint32_t  value = 0;

    assert (c_mutex_init (&mutex));
    assert (c_cond_init (&condition));
    assert (c_rec_mutex_init (&recursive));
    assert (c_rw_lock_init (&rwLock));

    c_mutex_lock (&mutex);
    assert (!c_mutex_try_lock (&mutex));
    assert (c_cond_wait_timeout (&condition, &mutex, 0) == 1);
    c_mutex_unlock (&mutex);

    c_rec_mutex_lock (&recursive);
    assert (c_rec_mutex_try_lock (&recursive));
    c_rec_mutex_unlock (&recursive);
    c_rec_mutex_unlock (&recursive);

    c_rw_lock_reader_lock (&rwLock);
    assert (!c_rw_lock_writer_try_lock (&rwLock));
    c_rw_lock_reader_unlock (&rwLock);
    assert (c_rw_lock_writer_try_lock (&rwLock));
    c_rw_lock_writer_unlock (&rwLock);

    {
        WorkerData data = {&mutex, &value};
#ifdef _WIN32
        HANDLE   threads[4];
        uint32_t index;
        for (index = 0; index < 4; ++index) {
            threads[index] = CreateThread (NULL, 0, worker, &data, 0, NULL);
            assert (threads[index] != NULL);
        }
        for (index = 0; index < 4; ++index) {
            assert (WaitForSingleObject (threads[index], INFINITE) == WAIT_OBJECT_0);
            assert (CloseHandle (threads[index]) != 0);
        }
#else
        pthread_t threads[4];
        uint32_t  index;
        for (index = 0; index < 4; ++index)
            assert (pthread_create (&threads[index], NULL, worker, &data) == 0);
        for (index = 0; index < 4; ++index)
            assert (pthread_join (threads[index], NULL) == 0);
#endif
    }
    assert (value == 40000);

    c_rw_lock_clear (&rwLock);
    c_rec_mutex_clear (&recursive);
    c_cond_clear (&condition);
    c_mutex_clear (&mutex);
    return 0;
}
