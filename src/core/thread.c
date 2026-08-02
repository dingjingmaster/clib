#include "thread.h"

#include "internal/portability/tls.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

static C_INTERNAL_THREAD_LOCAL uint8_t gsThreadIdentity;

struct _CThread
{
    CThreadFunc func;
    void*       userData;
    bool        joined;
#ifdef _WIN32
    HANDLE handle;
#else
    pthread_t handle;
#endif
};

#ifdef _WIN32
static DWORD WINAPI c_thread_entry (void* argument)
#else
static void* c_thread_entry (void* argument)
#endif
{
    CThread* thread = (CThread*)argument;
    thread->func (thread->userData);
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

CThreadId c_thread_self (void)
{
    return (CThreadId)(uintptr_t)&gsThreadIdentity;
}

bool c_thread_equal (CThreadId left, CThreadId right)
{
    return left == right;
}

CThread* c_thread_new (CThreadFunc func, void* userData)
{
    CThread* thread;
    if (func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    thread = (CThread*)c_malloc (sizeof (*thread));
    if (thread == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    thread->func = func;
    thread->userData = userData;
    thread->joined = false;
#ifdef _WIN32
    thread->handle = CreateThread (NULL, 0, c_thread_entry, thread, 0, NULL);
    if (thread->handle == NULL) {
        c_free (thread);
        errno = EAGAIN;
        return NULL;
    }
#else
    if (pthread_create (&thread->handle, NULL, c_thread_entry, thread) != 0) {
        c_free (thread);
        errno = EAGAIN;
        return NULL;
    }
#endif
    return thread;
}

bool c_thread_join (CThread* thread)
{
    if (thread == NULL) {
        errno = EINVAL;
        return false;
    }
    if (thread->joined) {
        errno = EALREADY;
        return false;
    }
#ifdef _WIN32
    if (WaitForSingleObject (thread->handle, INFINITE) != WAIT_OBJECT_0) {
        errno = EIO;
        return false;
    }
    CloseHandle (thread->handle);
#else
    if (pthread_join (thread->handle, NULL) != 0) {
        errno = EIO;
        return false;
    }
#endif
    thread->joined = true;
    return true;
}

bool c_thread_free (CThread* thread)
{
    if (thread == NULL)
        return true;
    if (!thread->joined) {
        errno = EBUSY;
        return false;
    }
    c_free (thread);
    return true;
}
