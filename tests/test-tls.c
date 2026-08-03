#include <clib/atomic.h>
#include <clib/thread.h>
#include <clib/tls.h>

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
    CTlsKey   key;
    uintptr_t value;
} ThreadData;

static CAtomicInt destroyed;

static void destroy_value (void* value)
{
    assert (value != NULL);
    c_atomic_int_inc (&destroyed);
}

static void clib_thread_worker (void* argument)
{
    CTlsKey* key = (CTlsKey*)argument;
    assert (c_tls_set (*key, (void*)(uintptr_t)4));
}

#ifdef _WIN32
static DWORD WINAPI worker (void* argument)
#else
static void* worker (void* argument)
#endif
{
    ThreadData* data = (ThreadData*)argument;
    assert (c_tls_get (data->key) == NULL);
    assert (c_tls_set (data->key, (void*)data->value));
    assert (c_tls_get (data->key) == (void*)data->value);
    c_tls_thread_cleanup ();
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

int main (void)
{
    CTlsKey    key;
    CTlsKey    allKeys[32];
    ThreadData data[2];
    uint32_t   index;

    c_atomic_int_init (&destroyed, 0);

    assert (c_tls_key_new_full (&key, destroy_value));
    assert (c_tls_get (key) == NULL);
    assert (c_tls_set (key, (void*)(uintptr_t)1));
    assert (c_tls_get (key) == (void*)(uintptr_t)1);
    data[0] = (ThreadData){key, (uintptr_t)2};
    data[1] = (ThreadData){key, (uintptr_t)3};
#ifdef _WIN32
    {
        HANDLE threads[2];
        for (index = 0; index < 2; ++index) {
            threads[index] = CreateThread (NULL, 0, worker, &data[index], 0, NULL);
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
            assert (pthread_create (&threads[index], NULL, worker, &data[index]) == 0);
        for (index = 0; index < 2; ++index)
            assert (pthread_join (threads[index], NULL) == 0);
    }
#endif
    assert (c_atomic_int_get (&destroyed) == 2);
    {
        CThread* thread = c_thread_new (clib_thread_worker, &key);
        assert (thread != NULL);
        assert (c_thread_join (thread));
        assert (c_thread_free (thread));
        assert (c_atomic_int_get (&destroyed) == 3);
    }
    assert (c_tls_key_free (key));
    assert (!c_tls_set (key, NULL));
    for (index = 0; index < 32; ++index)
        assert (c_tls_key_new (&allKeys[index]));
    errno = 0;
    assert (!c_tls_key_new (&key));
    assert (errno == ENOSPC);
    for (index = 0; index < 32; ++index)
        assert (c_tls_key_free (allKeys[index]));
    assert (c_tls_key_new (&key));
    assert (c_tls_key_free (key));
    return 0;
}
