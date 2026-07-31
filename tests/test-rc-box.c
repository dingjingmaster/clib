#include <clib/rc-box.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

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

typedef struct _AlignedValue AlignedValue;
typedef struct _ThreadData   ThreadData;

struct _AlignedValue
{
    long double value;
    void*       pointer;
    uint64_t    integer;
};

struct _ThreadData
{
    void* box;
};

static uint32_t gsDestroyCount = 0;

static void destroy_box (void* data)
{
    unsigned char* bytes = (unsigned char*)data;

    assert (bytes[0] == 0x5a);
    ++gsDestroyCount;
}

#if defined(_WIN32)
static DWORD WINAPI box_worker (LPVOID data)
#else
static void* box_worker (void* data)
#endif
{
    ThreadData* threadData = (ThreadData*)data;
    uint32_t    iteration = 0;

    for (iteration = 0; iteration < ITERATION_COUNT; ++iteration) {
        void* reference = c_atomic_rc_box_ref (threadData->box);

        c_atomic_rc_box_unref (reference);
    }

#if defined(_WIN32)
    return 0;
#else
    return NULL;
#endif
}

static void test_rc_box (void)
{
    static const unsigned char source[] = {1, 2, 3, 4};
    AlignedValue*              aligned = NULL;
    unsigned char*             bytes = NULL;
    unsigned char*             copy = NULL;

    aligned = (AlignedValue*)c_rc_box_alloc (sizeof (*aligned));
    assert (aligned != NULL);
    aligned->value = 1.0L;
    aligned->pointer = aligned;
    aligned->integer = UINT64_MAX;
    assert (aligned->value == 1.0L);
    assert (aligned->pointer == aligned);
    assert (aligned->integer == UINT64_MAX);
    assert (c_rc_box_size (aligned) == sizeof (*aligned));
    c_rc_box_unref (aligned);

    bytes = (unsigned char*)c_rc_box_alloc_zero (16);
    assert (bytes != NULL);
    assert (c_rc_box_size (bytes) == 16);
    assert (bytes[0] == 0);
    assert (bytes[15] == 0);
    bytes[0] = 0x5a;
    assert (c_rc_box_ref (bytes) == bytes);
    c_rc_box_unref_full (bytes, destroy_box);
    assert (gsDestroyCount == 0);
    c_rc_box_unref_full (bytes, destroy_box);
    assert (gsDestroyCount == 1);

    copy = (unsigned char*)c_rc_box_duplicate (source, sizeof (source));
    assert (copy != NULL);
    assert (c_rc_box_size (copy) == sizeof (source));
    assert (memcmp (copy, source, sizeof (source)) == 0);
    c_rc_box_unref (copy);

    errno = 0;
    assert (c_rc_box_alloc (0) == NULL);
    assert (errno == EINVAL);
    errno = 0;
    assert (c_rc_box_alloc (SIZE_MAX) == NULL);
    assert (errno == EOVERFLOW);
    errno = 0;
    assert (c_rc_box_duplicate (NULL, 1) == NULL);
    assert (errno == EINVAL);
}

static void test_atomic_rc_box (void)
{
    ThreadData data;
    uint32_t   threadIndex = 0;

#if defined(_WIN32)
    HANDLE threads[THREAD_COUNT];
#else
    pthread_t threads[THREAD_COUNT];
#endif

    data.box = c_atomic_rc_box_alloc_zero (32);
    assert (data.box != NULL);
    assert (c_atomic_rc_box_size (data.box) == 32);
    ((unsigned char*)data.box)[0] = 0x5a;

    for (threadIndex = 0; threadIndex < THREAD_COUNT; ++threadIndex) {
#if defined(_WIN32)
        threads[threadIndex] = CreateThread (NULL, 0, box_worker, &data, 0, NULL);
        assert (threads[threadIndex] != NULL);
#else
        assert (pthread_create (&threads[threadIndex], NULL, box_worker, &data) == 0);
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

    c_atomic_rc_box_unref_full (data.box, destroy_box);
    assert (gsDestroyCount == 2);
}

int main (void)
{
    test_rc_box ();
    test_atomic_rc_box ();
    return 0;
}
