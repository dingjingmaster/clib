#include <clib/spin-lock.h>

#include <assert.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct
{
    CSpinLock* lock;
    uint32_t*  value;
} ThreadData;

static void increment (ThreadData* data)
{
    uint32_t index;
    for (index = 0; index < 10000; ++index) {
        c_spin_lock_lock (data->lock);
        ++*data->value;
        c_spin_lock_unlock (data->lock);
    }
}

#ifdef _WIN32
static DWORD WINAPI worker (void* argument)
{
    increment ((ThreadData*)argument);
    return 0;
}
#else
static void* worker (void* argument)
{
    increment ((ThreadData*)argument);
    return NULL;
}
#endif

int main (void)
{
    CSpinLock lock;
    uint32_t  value = 0;
    ThreadData data = {&lock, &value};

    c_spin_lock_init (&lock);
    assert (c_spin_lock_try_lock (&lock));
    assert (!c_spin_lock_try_lock (&lock));
    c_spin_lock_unlock (&lock);
    assert (c_spin_lock_try_lock (&lock));
    c_spin_lock_unlock (&lock);
#ifdef _WIN32
    {
        HANDLE threads[4];
        uint32_t index;
        for (index = 0; index < 4; ++index) {
            threads[index] = CreateThread (NULL, 0, worker, &data, 0, NULL);
            assert (threads[index] != NULL);
        }
        for (index = 0; index < 4; ++index) {
            assert (WaitForSingleObject (threads[index], INFINITE) == WAIT_OBJECT_0);
            assert (CloseHandle (threads[index]) != 0);
        }
    }
#else
    {
        pthread_t threads[4];
        uint32_t  index;
        for (index = 0; index < 4; ++index)
            assert (pthread_create (&threads[index], NULL, worker, &data) == 0);
        for (index = 0; index < 4; ++index)
            assert (pthread_join (threads[index], NULL) == 0);
    }
#endif
    assert (value == 40000);
    return 0;
}
