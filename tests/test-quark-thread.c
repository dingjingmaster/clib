#include <clib/quark.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <pthread.h>
#endif

enum
{
    THREAD_COUNT = 8,
    QUARK_COUNT = 256,
    REPEAT_COUNT = 32,
    TEXT_CAPACITY = 32
};

typedef struct _ThreadData ThreadData;

struct _ThreadData
{
    CQuark quarks[QUARK_COUNT];
};

#if defined(_WIN32)
static DWORD WINAPI intern_worker (LPVOID data)
#else
static void* intern_worker (void* data)
#endif
{
    ThreadData* threadData = (ThreadData*)data;
    uint32_t    repeat = 0;
    uint32_t    index = 0;
    char        text[TEXT_CAPACITY];

    for (repeat = 0; repeat < REPEAT_COUNT; ++repeat) {
        for (index = 0; index < QUARK_COUNT; ++index) {
            int length = snprintf (text, sizeof (text), "thread-quark-%u", (unsigned int)index);

            assert (length > 0);
            assert ((size_t)length < sizeof (text));
            threadData->quarks[index] = c_quark_from_string (text);
            assert (threadData->quarks[index] != C_QUARK_INVALID);
        }
    }

#if defined(_WIN32)
    return 0;
#else
    return NULL;
#endif
}

int main (void)
{
    ThreadData data[THREAD_COUNT];
    uint32_t   threadIndex = 0;
    uint32_t   quarkIndex = 0;

#if defined(_WIN32)
    HANDLE threads[THREAD_COUNT];
#else
    pthread_t threads[THREAD_COUNT];
#endif

    for (threadIndex = 0; threadIndex < THREAD_COUNT; ++threadIndex) {
#if defined(_WIN32)
        threads[threadIndex] = CreateThread (NULL, 0, intern_worker, &data[threadIndex], 0, NULL);
        assert (threads[threadIndex] != NULL);
#else
        assert (pthread_create (&threads[threadIndex], NULL, intern_worker, &data[threadIndex]) == 0);
#endif
    }

    for (threadIndex = 0; threadIndex < THREAD_COUNT; ++threadIndex) {
#if defined(_WIN32)
        assert (WaitForSingleObject (threads[threadIndex], INFINITE) == WAIT_OBJECT_0);
        assert (CloseHandle (threads[threadIndex]) != 0);
#else
        assert (pthread_join (threads[threadIndex], NULL) == 0);
#endif
    }

    for (quarkIndex = 0; quarkIndex < QUARK_COUNT; ++quarkIndex) {
        CQuark expected = data[0].quarks[quarkIndex];

        for (threadIndex = 1; threadIndex < THREAD_COUNT; ++threadIndex) {
            assert (data[threadIndex].quarks[quarkIndex] == expected);
        }
    }

    return 0;
}
