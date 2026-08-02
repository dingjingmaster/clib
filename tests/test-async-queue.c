#include <clib/async-queue.h>

#include <assert.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct
{
    CAsyncQueue* queue;
    uint32_t     start;
    uint32_t     count;
} WorkerData;

#ifdef _WIN32
static DWORD WINAPI producer (void* argument)
#else
static void* producer (void* argument)
#endif
{
    WorkerData* data = (WorkerData*)argument;
    uint32_t    index;
    for (index = 0; index < data->count; ++index)
        assert (c_async_queue_push (data->queue, (void*)(uintptr_t)(data->start + index + 1)) == 0);
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

int main (void)
{
    CAsyncQueue* queue = c_async_queue_new (NULL);
    WorkerData   data[2];
    uint32_t     received = 0;
    uint32_t     index;
    void*        value;

    assert (queue != NULL);
    assert (!c_async_queue_try_pop (queue, &value));
    data[0] = (WorkerData){queue, 0, 1000};
    data[1] = (WorkerData){queue, 1000, 1000};
#ifdef _WIN32
    {
        HANDLE threads[2];
        for (index = 0; index < 2; ++index) {
            threads[index] = CreateThread (NULL, 0, producer, &data[index], 0, NULL);
            assert (threads[index] != NULL);
        }
        for (index = 0; index < 2; ++index) {
            assert (WaitForSingleObject (threads[index], INFINITE) == WAIT_OBJECT_0);
            assert (CloseHandle (threads[index]) != 0);
        }
    }
#else
    {
        pthread_t threads[2];
        for (index = 0; index < 2; ++index)
            assert (pthread_create (&threads[index], NULL, producer, &data[index]) == 0);
        for (index = 0; index < 2; ++index)
            assert (pthread_join (threads[index], NULL) == 0);
    }
#endif
    assert (c_async_queue_length (queue) == 2000);
    while (c_async_queue_try_pop (queue, &value)) {
        assert ((uintptr_t)value >= 1 && (uintptr_t)value <= 2000);
        ++received;
    }
    assert (received == 2000);
    assert (c_async_queue_length (queue) == 0);
    c_async_queue_free (queue);
    return 0;
}
