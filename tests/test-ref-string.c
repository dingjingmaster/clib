#include <clib/ref-string.h>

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
    ITERATION_COUNT = 1000
};

typedef struct _ThreadData ThreadData;

struct _ThreadData
{
    CRefString* value;
};

#if defined(_WIN32)
static DWORD WINAPI intern_worker (LPVOID data)
#else
static void* intern_worker (void* data)
#endif
{
    static const char text[] = {'s', 'h', 'a', 'r', 'e', 'd', '\0', 'x'};
    ThreadData*       threadData = (ThreadData*)data;
    uint32_t          iteration = 0;

    for (iteration = 0; iteration < ITERATION_COUNT; ++iteration) {
        CRefString* value = c_ref_string_intern (text, sizeof (text));

        assert (value != NULL);
        if (iteration + 1 == ITERATION_COUNT) {
            threadData->value = value;
        } else {
            c_ref_string_unref (value);
        }
    }

#if defined(_WIN32)
    return 0;
#else
    return NULL;
#endif
}

static void test_ref_string (void)
{
    static const char embedded[] = {'a', '\0', 'b'};
    CRefString*       text = NULL;
    CRefString*       first = NULL;
    CRefString*       second = NULL;
    CRefString*       different = NULL;

    text = c_ref_string_new ("hello");
    assert (text != NULL);
    assert (c_ref_string_length (text) == 5);
    assert (strcmp (c_ref_string_data (text), "hello") == 0);
    assert (c_ref_string_ref (text) == text);
    c_ref_string_unref (text);
    c_ref_string_unref (text);

    first = c_ref_string_new_length (embedded, sizeof (embedded));
    second = c_ref_string_new_length (embedded, sizeof (embedded));
    different = c_ref_string_new_length (embedded, 2);
    assert (first != NULL);
    assert (second != NULL);
    assert (different != NULL);
    assert (c_ref_string_length (first) == sizeof (embedded));
    assert (memcmp (c_ref_string_data (first), embedded, sizeof (embedded)) == 0);
    assert (c_ref_string_data (first)[sizeof (embedded)] == '\0');
    assert (c_ref_string_equal (first, second));
    assert (!c_ref_string_equal (first, different));
    c_ref_string_unref (first);
    c_ref_string_unref (second);
    c_ref_string_unref (different);

    errno = 0;
    assert (c_ref_string_new (NULL) == NULL);
    assert (errno == EINVAL);
    errno = 0;
    assert (c_ref_string_new_length ("", SIZE_MAX) == NULL);
    assert (errno == EOVERFLOW);
}

static void test_intern (void)
{
    static const char embedded[] = {'a', '\0', 'b'};
    CRefString*       first = c_ref_string_intern (embedded, sizeof (embedded));
    CRefString*       second = c_ref_string_intern (embedded, sizeof (embedded));
    CRefString*       recreated = NULL;

    assert (first != NULL);
    assert (second == first);
    c_ref_string_unref (first);
    c_ref_string_unref (second);

    recreated = c_ref_string_intern (embedded, sizeof (embedded));
    assert (recreated != NULL);
    assert (c_ref_string_length (recreated) == sizeof (embedded));
    assert (memcmp (c_ref_string_data (recreated), embedded, sizeof (embedded)) == 0);
    c_ref_string_unref (recreated);
}

static void test_threaded_intern (void)
{
    ThreadData data[THREAD_COUNT];
    uint32_t   threadIndex = 0;

#if defined(_WIN32)
    HANDLE threads[THREAD_COUNT];
#else
    pthread_t threads[THREAD_COUNT];
#endif

    memset (data, 0, sizeof (data));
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

    for (threadIndex = 1; threadIndex < THREAD_COUNT; ++threadIndex) {
        assert (data[threadIndex].value == data[0].value);
    }
    for (threadIndex = 0; threadIndex < THREAD_COUNT; ++threadIndex) {
        c_ref_string_unref (data[threadIndex].value);
    }
}

int main (void)
{
    test_ref_string ();
    test_intern ();
    test_threaded_intern ();
    return 0;
}
