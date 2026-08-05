#include <clib/async-queue.h>

#include <assert.h>
#include <errno.h>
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

typedef struct
{
    CAsyncQueue* queue;
    uint32_t*    received;
    uint32_t     count;
} ConsumerData;

static int compare_pointer_values (const void* left, const void* right, void* userData)
{
    (void)userData;
    if ((uintptr_t)left < (uintptr_t)right)
        return -1;
    if ((uintptr_t)left > (uintptr_t)right)
        return 1;
    return 0;
}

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

#ifdef _WIN32
static DWORD WINAPI consumer (void* argument)
#else
static void* consumer (void* argument)
#endif
{
    ConsumerData* data = (ConsumerData*)argument;
    void*         value;
    while (*data->received < data->count) {
        assert (c_async_queue_pop (data->queue, &value));
        ++*data->received;
    }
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
    ConsumerData consumerData;
    uint32_t     index;
    void*        value;

    assert (queue != NULL);
    assert (c_async_queue_ref (queue) == queue);
    c_async_queue_unref (queue);
    assert (!c_async_queue_try_pop (queue, &value));
    assert (c_async_queue_push (queue, (void*)1) == 0);
    assert (c_async_queue_push_front (queue, (void*)2) == 0);
    assert (c_async_queue_length (queue) == 2);
    assert (c_async_queue_lock (queue) == 0);
    assert (c_async_queue_push_unlocked (queue, (void*)5) == 0);
    assert (c_async_queue_push_sorted_unlocked (queue, (void*)3, compare_pointer_values, NULL) == 0);
    assert (c_async_queue_length_unlocked (queue) == 4);
    assert (c_async_queue_unlock (queue) == 0);
    assert (c_async_queue_remove (queue, (void*)1));
    value = NULL;
    assert (c_async_queue_try_pop (queue, &value) && value == (void*)2);
    value = NULL;
    assert (c_async_queue_try_pop (queue, &value) && value == (void*)3);
    value = NULL;
    assert (c_async_queue_try_pop (queue, &value) && value == (void*)5);
    value = (void*)0x1234;
    errno = 0;
    assert (!c_async_queue_pop_timeout (queue, &value, 0) && errno == ETIMEDOUT && value == (void*)0x1234);
    errno = 0;
    assert (!c_async_queue_pop_timeout (queue, &value, 5) && errno == ETIMEDOUT && value == (void*)0x1234);
    assert (c_async_queue_push (queue, (void*)7) == 0);
    value = NULL;
    assert (c_async_queue_pop_timeout (queue, &value, 0) && value == (void*)7);
    data[0] = (WorkerData){queue, 0, 1000};
    data[1] = (WorkerData){queue, 1000, 1000};
    consumerData = (ConsumerData){queue, &received, 2000};
#ifdef _WIN32
    {
        HANDLE threads[3];
        threads[2] = CreateThread (NULL, 0, consumer, &consumerData, 0, NULL);
        assert (threads[2] != NULL);
        for (index = 0; index < 2; ++index) {
            threads[index] = CreateThread (NULL, 0, producer, &data[index], 0, NULL);
            assert (threads[index] != NULL);
        }
        for (index = 0; index < 3; ++index) {
            assert (WaitForSingleObject (threads[index], INFINITE) == WAIT_OBJECT_0);
            assert (CloseHandle (threads[index]) != 0);
        }
    }
#else
    {
        pthread_t threads[3];
        assert (pthread_create (&threads[2], NULL, consumer, &consumerData) == 0);
        for (index = 0; index < 2; ++index)
            assert (pthread_create (&threads[index], NULL, producer, &data[index]) == 0);
        for (index = 0; index < 3; ++index)
            assert (pthread_join (threads[index], NULL) == 0);
    }
#endif
    assert (received == 2000);
    assert (c_async_queue_length (queue) == 0);
    assert (!c_async_queue_is_closed (queue));
    assert (c_async_queue_close (queue));
    assert (!c_async_queue_close (queue));
    assert (c_async_queue_is_closed (queue));
    errno = 0;
    assert (c_async_queue_push (queue, NULL) == -1);
    assert (errno == EPIPE);
    value = (void*)0x5678;
    errno = 0;
    assert (!c_async_queue_pop_timeout (queue, &value, 10) && errno == 0 && value == (void*)0x5678);
    assert (!c_async_queue_pop (queue, &value));
    c_async_queue_free (queue);
    return 0;
}
