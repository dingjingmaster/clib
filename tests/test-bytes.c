#include <clib/bytes.h>
#include <clib/memory.h>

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

typedef struct _ThreadData ThreadData;

struct _ThreadData
{
    CBytes* bytes;
};

static uint32_t gsDestroyCount = 0;
static void*    gsDestroyedData = NULL;
static void*    gsDestroyedUserData = NULL;

static void destroy_bytes (void* data, size_t size, void* userData)
{
    assert (size == 4);
    ++gsDestroyCount;
    gsDestroyedData = data;
    gsDestroyedUserData = userData;
    c_free (data);
}

#if defined(_WIN32)
static DWORD WINAPI bytes_worker (LPVOID data)
#else
static void* bytes_worker (void* data)
#endif
{
    ThreadData* threadData = (ThreadData*)data;
    uint32_t    iteration = 0;

    for (iteration = 0; iteration < ITERATION_COUNT; ++iteration) {
        CBytes* reference = c_bytes_ref (threadData->bytes);

        assert (c_bytes_size (reference) == 4);
        c_bytes_unref (reference);
    }

#if defined(_WIN32)
    return 0;
#else
    return NULL;
#endif
}

static void test_constructors (void)
{
    static const unsigned char staticData[] = {9, 8, 7, 6};
    unsigned char              source[] = {1, 2, 3, 4};
    unsigned char*             taken = NULL;
    unsigned char*             custom = NULL;
    const unsigned char*       data = NULL;
    CBytes*                    bytes = NULL;
    int                        userData = 42;

    bytes = c_bytes_new (source, sizeof (source));
    assert (bytes != NULL);
    source[0] = 9;
    data = (const unsigned char*)c_bytes_data (bytes);
    assert (data[0] == 1);
    assert (c_bytes_size (bytes) == sizeof (source));
    c_bytes_unref (bytes);

    taken = (unsigned char*)c_malloc (4);
    assert (taken != NULL);
    memcpy (taken, source, 4);
    bytes = c_bytes_new_take (taken, 4);
    assert (bytes != NULL);
    assert (c_bytes_data (bytes) == taken);
    c_bytes_unref (bytes);

    bytes = c_bytes_new_static (staticData, sizeof (staticData));
    assert (bytes != NULL);
    assert (c_bytes_data (bytes) == staticData);
    c_bytes_unref (bytes);

    custom = (unsigned char*)c_malloc (4);
    assert (custom != NULL);
    memcpy (custom, source, 4);
    bytes = c_bytes_new_with_destroy (custom, 4, destroy_bytes, &userData);
    assert (bytes != NULL);
    c_bytes_unref (bytes);
    assert (gsDestroyCount == 1);
    assert (gsDestroyedData == custom);
    assert (gsDestroyedUserData == &userData);

    bytes = c_bytes_new (NULL, 0);
    assert (bytes != NULL);
    assert (c_bytes_size (bytes) == 0);
    c_bytes_unref (bytes);

    errno = 0;
    assert (c_bytes_new (NULL, 1) == NULL);
    assert (errno == EINVAL);
    errno = 0;
    assert (c_bytes_new_with_destroy (NULL, 1, destroy_bytes, &userData) == NULL);
    assert (errno == EINVAL);
    assert (gsDestroyCount == 1);
}

static void test_threaded_references (void)
{
    static const unsigned char source[] = {1, 2, 3, 4};
    ThreadData                 data;
    uint32_t                   threadIndex = 0;

#if defined(_WIN32)
    HANDLE threads[THREAD_COUNT];
#else
    pthread_t threads[THREAD_COUNT];
#endif

    data.bytes = c_bytes_new (source, sizeof (source));
    assert (data.bytes != NULL);

    for (threadIndex = 0; threadIndex < THREAD_COUNT; ++threadIndex) {
#if defined(_WIN32)
        threads[threadIndex] = CreateThread (NULL, 0, bytes_worker, &data, 0, NULL);
        assert (threads[threadIndex] != NULL);
#else
        assert (pthread_create (&threads[threadIndex], NULL, bytes_worker, &data) == 0);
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

    c_bytes_unref (data.bytes);
}

int main (void)
{
    test_constructors ();
    test_threaded_references ();
    return 0;
}
