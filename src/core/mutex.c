#include "mutex.h"

#include "internal/portability/wait.h"

#include <clib/memory.h>

typedef struct
{
    CInternalMutex value;
} CMutexPrivate;

bool c_mutex_init (CMutex* mutex)
{
    CMutexPrivate* privateMutex;

    if (mutex == NULL)
        return false;
    mutex->impl = NULL;
    privateMutex = (CMutexPrivate*)c_malloc (sizeof (*privateMutex));
    if (privateMutex == NULL || !c_internal_mutex_init (&privateMutex->value)) {
        c_free (privateMutex);
        return false;
    }
    mutex->impl = privateMutex;
    return true;
}

void c_mutex_clear (CMutex* mutex)
{
    CMutexPrivate* privateMutex;

    if (mutex == NULL)
        return;
    privateMutex = (CMutexPrivate*)mutex->impl;
    if (privateMutex != NULL) {
        c_internal_mutex_destroy (&privateMutex->value);
        c_free (privateMutex);
        mutex->impl = NULL;
    }
}

void c_mutex_lock (CMutex* mutex)
{
    if (mutex != NULL && mutex->impl != NULL)
        c_internal_mutex_lock (&((CMutexPrivate*)mutex->impl)->value);
}

bool c_mutex_try_lock (CMutex* mutex)
{
    return mutex != NULL && mutex->impl != NULL && c_internal_mutex_try_lock (&((CMutexPrivate*)mutex->impl)->value);
}

void c_mutex_unlock (CMutex* mutex)
{
    if (mutex != NULL && mutex->impl != NULL)
        c_internal_mutex_unlock (&((CMutexPrivate*)mutex->impl)->value);
}
