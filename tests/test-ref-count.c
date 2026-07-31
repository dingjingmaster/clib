#include <clib/ref-count.h>

#include <assert.h>
#include <stdint.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <pthread.h>
#endif

enum
{
    THREAD_COUNT = 8,
    ITERATION_COUNT = 10000
};

typedef struct _ThreadData ThreadData;

struct _ThreadData
{
    CAtomicRefCount* refCount;
};

#if defined(_WIN32)
static DWORD WINAPI ref_worker (LPVOID data)
#else
static void* ref_worker (void* data)
#endif
{
    ThreadData* threadData = (ThreadData*)data;
    uint32_t    iteration = 0;

    for (iteration = 0; iteration < ITERATION_COUNT; ++iteration) {
        c_atomic_ref_count_inc (threadData->refCount);
    }
    for (iteration = 0; iteration < ITERATION_COUNT; ++iteration) {
        assert (!c_atomic_ref_count_dec (threadData->refCount));
    }

#if defined(_WIN32)
    return 0;
#else
    return NULL;
#endif
}

static void test_ref_count (void)
{
    CRefCount refCount = 0;

    assert (sizeof (CRefCount) == 4);
    c_ref_count_init (&refCount);
    assert (c_ref_count_compare (&refCount, 1));
    c_ref_count_inc (&refCount);
    assert (c_ref_count_compare (&refCount, 2));
    assert (!c_ref_count_dec (&refCount));
    assert (c_ref_count_dec (&refCount));

    refCount = UINT32_MAX;
    c_ref_count_inc (&refCount);
    assert (c_ref_count_compare (&refCount, UINT32_MAX));
    assert (!c_ref_count_dec (&refCount));
}

static void test_atomic_ref_count (void)
{
    CAtomicRefCount refCount = 0;
    ThreadData      data;
    uint32_t        threadIndex = 0;

#if defined(_WIN32)
    HANDLE threads[THREAD_COUNT];
#else
    pthread_t threads[THREAD_COUNT];
#endif

    assert (sizeof (CAtomicRefCount) == 4);
    c_atomic_ref_count_init (&refCount);
    assert (c_atomic_ref_count_compare (&refCount, 1));

    data.refCount = &refCount;
    for (threadIndex = 0; threadIndex < THREAD_COUNT; ++threadIndex) {
#if defined(_WIN32)
        threads[threadIndex] = CreateThread (NULL, 0, ref_worker, &data, 0, NULL);
        assert (threads[threadIndex] != NULL);
#else
        assert (pthread_create (&threads[threadIndex], NULL, ref_worker, &data) == 0);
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

    assert (c_atomic_ref_count_compare (&refCount, 1));
    assert (c_atomic_ref_count_dec (&refCount));

    refCount = UINT32_MAX;
    c_atomic_ref_count_inc (&refCount);
    assert (c_atomic_ref_count_compare (&refCount, UINT32_MAX));
    assert (!c_atomic_ref_count_dec (&refCount));
}

int main (void)
{
    test_ref_count ();
    test_atomic_ref_count ();
    return 0;
}
