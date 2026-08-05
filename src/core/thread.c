#include "thread.h"
#include "tls.h"

#include "internal/portability/tls.h"
#include "internal/portability/wait.h"

#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <sched.h>
#endif

static C_INTERNAL_THREAD_LOCAL uint8_t gsThreadIdentity;
static C_INTERNAL_THREAD_LOCAL CThread* gsCurrentThread;

struct _CThread
{
    CThreadFunc        func;
    void*              userData;
    char*              name;
    size_t             refs;
    bool               joined;
    bool               completed;
    CInternalMutex     mutex;
    CInternalCondition condition;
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
    gsCurrentThread = thread;
    thread->func (thread->userData);
    gsCurrentThread = NULL;
    c_tls_thread_cleanup ();
    c_internal_mutex_lock (&thread->mutex);
    thread->completed = true;
    c_internal_condition_notify_all (&thread->condition);
    c_internal_mutex_unlock (&thread->mutex);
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

void c_thread_yield (void)
{
#ifdef _WIN32
    (void)SwitchToThread ();
#else
    (void)sched_yield ();
#endif
}

CThread* c_thread_new (CThreadFunc func, void* userData)
{
    return c_thread_new_named (NULL, func, userData);
}

CThread* c_thread_new_named (const char* name, CThreadFunc func, void* userData)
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
    thread->name = NULL;
    thread->refs = 1;
    thread->joined = false;
    thread->completed = false;
    if (name != NULL) {
        thread->name = c_strdup (name);
        if (thread->name == NULL) {
            c_free (thread);
            return NULL;
        }
    }
    if (!c_internal_mutex_init (&thread->mutex)) {
        c_free (thread->name);
        c_free (thread);
        errno = ENOMEM;
        return NULL;
    }
    if (!c_internal_condition_init (&thread->condition)) {
        c_internal_mutex_destroy (&thread->mutex);
        c_free (thread->name);
        c_free (thread);
        errno = ENOMEM;
        return NULL;
    }
#ifdef _WIN32
    thread->handle = CreateThread (NULL, 0, c_thread_entry, thread, 0, NULL);
    if (thread->handle == NULL) {
        c_internal_condition_destroy (&thread->condition);
        c_internal_mutex_destroy (&thread->mutex);
        c_free (thread->name);
        c_free (thread);
        errno = EAGAIN;
        return NULL;
    }
#else
    if (pthread_create (&thread->handle, NULL, c_thread_entry, thread) != 0) {
        c_internal_condition_destroy (&thread->condition);
        c_internal_mutex_destroy (&thread->mutex);
        c_free (thread->name);
        c_free (thread);
        errno = EAGAIN;
        return NULL;
    }
#endif
    return thread;
}

CThread* c_thread_ref (CThread* thread)
{
    if (thread == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_internal_mutex_lock (&thread->mutex);
    ++thread->refs;
    c_internal_mutex_unlock (&thread->mutex);
    return thread;
}

static bool c_thread_destroy (CThread* thread)
{
    if (!thread->joined) {
        errno = EBUSY;
        return false;
    }
    c_internal_condition_destroy (&thread->condition);
    c_internal_mutex_destroy (&thread->mutex);
    c_free (thread->name);
    c_free (thread);
    return true;
}

void c_thread_unref (CThread* thread)
{
    bool destroy = false;

    if (thread == NULL)
        return;
    c_internal_mutex_lock (&thread->mutex);
    if (thread->refs > 0) {
        --thread->refs;
        destroy = thread->refs == 0;
    }
    c_internal_mutex_unlock (&thread->mutex);
    if (destroy)
        (void)c_thread_destroy (thread);
}

const char* c_thread_get_name (const CThread* thread)
{
    if (thread == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return thread->name;
}

CThread* c_thread_get_current (void)
{
    return gsCurrentThread;
}

bool c_thread_private_init (CThreadPrivate* privateKey, CDestroyNotify destroy)
{
    if (privateKey == NULL) {
        errno = EINVAL;
        return false;
    }
    if (!c_tls_key_new_full (&privateKey->key, destroy))
        return false;
    privateKey->destroy = destroy;
    return true;
}

void* c_thread_private_get (CThreadPrivate* privateKey)
{
    if (privateKey == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_tls_get (privateKey->key);
}

bool c_thread_private_set (CThreadPrivate* privateKey, void* value)
{
    if (privateKey == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_tls_set (privateKey->key, value);
}

bool c_thread_private_replace (CThreadPrivate* privateKey, void* value)
{
    void* oldValue;

    if (privateKey == NULL) {
        errno = EINVAL;
        return false;
    }
    oldValue = c_tls_get (privateKey->key);
    if (!c_tls_set (privateKey->key, value))
        return false;
    if (oldValue != NULL && privateKey->destroy != NULL)
        privateKey->destroy (oldValue);
    return true;
}

bool c_thread_private_clear (CThreadPrivate* privateKey)
{
    if (privateKey == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_tls_key_free (privateKey->key);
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

int c_thread_join_timeout (CThread* thread, uint32_t timeoutMs)
{
    int waitResult;
    if (thread == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (thread->joined) {
        errno = EALREADY;
        return -1;
    }
    c_internal_mutex_lock (&thread->mutex);
    if (!thread->completed) {
        waitResult =
            timeoutMs == 0 ? 1 : c_internal_condition_wait_timeout (&thread->condition, &thread->mutex, timeoutMs);
        if (waitResult < 0) {
            c_internal_mutex_unlock (&thread->mutex);
            errno = EIO;
            return -1;
        }
        if (!thread->completed) {
            c_internal_mutex_unlock (&thread->mutex);
            errno = ETIMEDOUT;
            return -1;
        }
    }
    c_internal_mutex_unlock (&thread->mutex);
    return c_thread_join (thread) ? 0 : -1;
}

bool c_thread_free (CThread* thread)
{
    if (thread == NULL)
        return true;
    if (!thread->joined) {
        errno = EBUSY;
        return false;
    }
    c_thread_unref (thread);
    return true;
}
