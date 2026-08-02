#include <clib/once.h>

#include <assert.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

typedef struct
{
    COnce*   once;
    uint32_t* calls;
} ThreadData;

static void initialize (void* userData)
{
    uint32_t* calls = (uint32_t*)userData;
    ++*calls;
}

#ifdef _WIN32
static DWORD WINAPI worker (void* argument)
#else
static void* worker (void* argument)
#endif
{
    ThreadData* data = (ThreadData*)argument;
    c_once_call (data->once, initialize, data->calls);
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

int main (void)
{
    COnce     once = C_ONCE_INIT;
    uint32_t  calls = 0;
    ThreadData data = {&once, &calls};
    uint32_t  index;

    c_once_call (&once, initialize, &calls);
    c_once_call (&once, initialize, &calls);
    assert (calls == 1);
#ifdef _WIN32
    {
        HANDLE threads[4];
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
        for (index = 0; index < 4; ++index)
            assert (pthread_create (&threads[index], NULL, worker, &data) == 0);
        for (index = 0; index < 4; ++index)
            assert (pthread_join (threads[index], NULL) == 0);
    }
#endif
    assert (calls == 1);
    c_once_init (&once);
    c_once_call (&once, initialize, &calls);
    assert (calls == 2);
    return 0;
}
