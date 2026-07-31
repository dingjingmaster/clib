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

static void test_slice_and_values (void)
{
    static const unsigned char source[] = {0, 1, 2, 3, 4, 5, 6, 7};
    static const unsigned char equalSource[] = {2, 3, 4, 5};
    CBytes*                    root = NULL;
    CBytes*                    slice = NULL;
    CBytes*                    nested = NULL;
    CBytes*                    equal = NULL;
    const unsigned char*       region = NULL;
    size_t                     index = 0;

    root = c_bytes_new (source, sizeof (source));
    assert (root != NULL);
    slice = c_bytes_slice (root, 2, 4);
    assert (slice != NULL);
    nested = c_bytes_slice (slice, 1, 2);
    assert (nested != NULL);
    equal = c_bytes_new (equalSource, sizeof (equalSource));
    assert (equal != NULL);

    assert (c_bytes_equal (slice, equal));
    assert (c_bytes_hash (slice) == c_bytes_hash (equal));
    assert (c_bytes_compare (nested, slice) > 0);
    assert (c_bytes_compare (slice, nested) < 0);

    region = (const unsigned char*)c_bytes_region (slice, 2, 1, 1);
    assert (region != NULL);
    assert (region[0] == 3);
    assert (region[1] == 4);
    region = (const unsigned char*)c_bytes_region (slice, 1, 4, 0);
    assert (region == (const unsigned char*)c_bytes_data (slice) + 4);

    errno = 0;
    assert (c_bytes_region (slice, 0, 0, 1) == NULL);
    assert (errno == EINVAL);
    errno = 0;
    assert (c_bytes_region (slice, SIZE_MAX, 0, 2) == NULL);
    assert (errno == ERANGE);
    errno = 0;
    assert (c_bytes_slice (slice, 4, 1) == NULL);
    assert (errno == ERANGE);

    for (index = 0; index <= sizeof (source); ++index) {
        size_t  length = sizeof (source) - index;
        CBytes* randomSlice = c_bytes_slice (root, index, length);

        assert (randomSlice != NULL);
        assert (c_bytes_size (randomSlice) == length);
        if (length != 0) {
            assert (memcmp (c_bytes_data (randomSlice), source + index, length) == 0);
        }
        c_bytes_unref (randomSlice);
    }

    c_bytes_unref (root);
    assert (((const unsigned char*)c_bytes_data (nested))[0] == 3);
    c_bytes_unref (slice);
    c_bytes_unref (nested);
    c_bytes_unref (equal);
}

static void test_unref_to_data (void)
{
    static const unsigned char source[] = {1, 2, 3, 4};
    unsigned char*             taken = NULL;
    void*                      result = (void*)(uintptr_t)1;
    size_t                     size = SIZE_MAX;
    CBytes*                    bytes = NULL;
    CBytes*                    retained = NULL;

    taken = (unsigned char*)c_memdup (source, sizeof (source));
    assert (taken != NULL);
    bytes = c_bytes_new_take (taken, sizeof (source));
    assert (bytes != NULL);
    assert (c_bytes_unref_to_data (bytes, &result, &size) == 0);
    assert (result == taken);
    assert (size == sizeof (source));
    c_free (result);

    bytes = c_bytes_new_static (source, sizeof (source));
    assert (bytes != NULL);
    retained = c_bytes_ref (bytes);
    result = (void*)(uintptr_t)1;
    size = SIZE_MAX;
    assert (c_bytes_unref_to_data (bytes, &result, &size) == 0);
    assert (result != source);
    assert (memcmp (result, source, sizeof (source)) == 0);
    assert (size == sizeof (source));
    assert (c_bytes_size (retained) == sizeof (source));
    c_free (result);
    c_bytes_unref (retained);

    bytes = c_bytes_new (NULL, 0);
    assert (bytes != NULL);
    result = (void*)(uintptr_t)1;
    size = SIZE_MAX;
    assert (c_bytes_unref_to_data (bytes, &result, &size) == 0);
    assert (result == NULL);
    assert (size == 0);

    bytes = c_bytes_new (source, sizeof (source));
    assert (bytes != NULL);
    size = SIZE_MAX;
    errno = 0;
    assert (c_bytes_unref_to_data (bytes, NULL, &size) == -1);
    assert (errno == EINVAL);
    assert (size == SIZE_MAX);
    assert (c_bytes_size (bytes) == sizeof (source));
    c_bytes_unref (bytes);
}

int main (void)
{
    test_constructors ();
    test_threaded_references ();
    test_slice_and_values ();
    test_unref_to_data ();
    return 0;
}
