#include "internal/portability/atomic.h"

#include <assert.h>
#include <stdint.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <pthread.h>
#endif

enum
{
    THREAD_COUNT = 4,
    INCREMENTS_PER_THREAD = 10000
};

typedef struct _ThreadData ThreadData;

struct _ThreadData
{
    CInternalAtomicUint32* value;
};

#if defined(_WIN32)
static DWORD WINAPI increment_worker (LPVOID data)
#else
static void* increment_worker (void* data)
#endif
{
    ThreadData* threadData = (ThreadData*)data;
    uint32_t    index = 0;

    for (index = 0; index < INCREMENTS_PER_THREAD; ++index) {
        c_internal_atomic_uint32_fetch_add (threadData->value, 1);
    }

#if defined(_WIN32)
    return 0;
#else
    return NULL;
#endif
}

static void test_uint32_operations (void)
{
    CInternalAtomicUint32 value;
    uint32_t              expected = 0;

    c_internal_atomic_uint32_init (&value, 2);
    assert (c_internal_atomic_uint32_load (&value) == 2);

    c_internal_atomic_uint32_store (&value, 3);
    assert (c_internal_atomic_uint32_load (&value) == 3);

    expected = 3;
    assert (c_internal_atomic_uint32_compare_exchange (&value, &expected, 5));
    assert (expected == 3);
    assert (c_internal_atomic_uint32_load (&value) == 5);

    expected = 4;
    assert (!c_internal_atomic_uint32_compare_exchange (&value, &expected, 7));
    assert (expected == 5);
    assert (c_internal_atomic_uint32_load (&value) == 5);

    assert (c_internal_atomic_uint32_fetch_add (&value, 7) == 5);
    assert (c_internal_atomic_uint32_load (&value) == 12);
}

static void test_pointer_operations (void)
{
    CInternalAtomicPointer value;
    void*                  expected = NULL;
    int                    first = 1;
    int                    second = 2;
    int                    third = 3;

    c_internal_atomic_pointer_init (&value, &first);
    assert (c_internal_atomic_pointer_load (&value) == &first);

    c_internal_atomic_pointer_store (&value, &second);
    assert (c_internal_atomic_pointer_load (&value) == &second);

    expected = &second;
    assert (c_internal_atomic_pointer_compare_exchange (&value, &expected, &third));
    assert (expected == &second);
    assert (c_internal_atomic_pointer_load (&value) == &third);

    expected = &first;
    assert (!c_internal_atomic_pointer_compare_exchange (&value, &expected, &second));
    assert (expected == &third);
    assert (c_internal_atomic_pointer_load (&value) == &third);
}

static void test_concurrent_increment (void)
{
    CInternalAtomicUint32 value;
    ThreadData            data;
    uint32_t              index = 0;

#if defined(_WIN32)
    HANDLE threads[THREAD_COUNT];
#else
    pthread_t threads[THREAD_COUNT];
#endif

    c_internal_atomic_uint32_init (&value, 0);
    data.value = &value;

    for (index = 0; index < THREAD_COUNT; ++index) {
#if defined(_WIN32)
        threads[index] = CreateThread (NULL, 0, increment_worker, &data, 0, NULL);
        assert (threads[index] != NULL);
#else
        assert (pthread_create (&threads[index], NULL, increment_worker, &data) == 0);
#endif
    }

    for (index = 0; index < THREAD_COUNT; ++index) {
#if defined(_WIN32)
        assert (WaitForSingleObject (threads[index], INFINITE) == WAIT_OBJECT_0);
        assert (CloseHandle (threads[index]) != 0);
#else
        assert (pthread_join (threads[index], NULL) == 0);
#endif
    }

    assert (c_internal_atomic_uint32_load (&value) == (uint32_t)(THREAD_COUNT * INCREMENTS_PER_THREAD));
}

int main (void)
{
    test_uint32_operations ();
    test_pointer_operations ();
    test_concurrent_increment ();

    return 0;
}
