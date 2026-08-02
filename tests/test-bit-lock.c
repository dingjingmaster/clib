#include <clib/bit-lock.h>

#include <assert.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct
{
    CAtomicUint* lock;
    uint32_t*    value;
} ThreadData;

static void increment (ThreadData* data)
{
    uint32_t index;
    for (index = 0; index < 10000; ++index) {
        c_bit_lock (data->lock, 0);
        ++*data->value;
        c_bit_unlock (data->lock, 0);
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
    CAtomicUint value = 0;

    assert (c_bit_try_lock (&value, 3));
    assert (!c_bit_try_lock (&value, 3));
    assert (c_bit_try_lock (&value, 4));
    c_bit_unlock (&value, 3);
    assert (c_bit_try_lock (&value, 3));
    c_bit_unlock (&value, 3);
    c_bit_unlock (&value, 4);
    assert (value == 0);
    assert (!c_bit_try_lock (&value, 32));
    c_bit_lock (&value, 1);
    assert ((value & 2u) != 0);
    c_bit_unlock (&value, 1);
    assert (value == 0);

    {
        uint32_t   counter = 0;
        ThreadData data = {&value, &counter};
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
        assert (counter == 40000);
    }

    return 0;
}
