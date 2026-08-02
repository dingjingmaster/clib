#include "rec-mutex.h"

#include "internal/portability/wait.h"

#include <clib/memory.h>

typedef struct
{
    CInternalRecursiveMutex value;
} CRecMutexPrivate;

bool c_rec_mutex_init (CRecMutex* mutex)
{
    CRecMutexPrivate* privateMutex;

    if (mutex == NULL)
        return false;
    mutex->impl = NULL;
    privateMutex = (CRecMutexPrivate*)c_malloc (sizeof (*privateMutex));
    if (privateMutex == NULL || !c_internal_recursive_mutex_init (&privateMutex->value)) {
        c_free (privateMutex);
        return false;
    }
    mutex->impl = privateMutex;
    return true;
}

void c_rec_mutex_clear (CRecMutex* mutex)
{
    CRecMutexPrivate* privateMutex;

    if (mutex == NULL)
        return;
    privateMutex = (CRecMutexPrivate*)mutex->impl;
    if (privateMutex != NULL) {
        c_internal_recursive_mutex_destroy (&privateMutex->value);
        c_free (privateMutex);
        mutex->impl = NULL;
    }
}

void c_rec_mutex_lock (CRecMutex* mutex)
{
    if (mutex != NULL && mutex->impl != NULL)
        c_internal_recursive_mutex_lock (&((CRecMutexPrivate*)mutex->impl)->value);
}

bool c_rec_mutex_try_lock (CRecMutex* mutex)
{
    return mutex != NULL && mutex->impl != NULL &&
           c_internal_recursive_mutex_try_lock (&((CRecMutexPrivate*)mutex->impl)->value);
}

void c_rec_mutex_unlock (CRecMutex* mutex)
{
    if (mutex != NULL && mutex->impl != NULL)
        c_internal_recursive_mutex_unlock (&((CRecMutexPrivate*)mutex->impl)->value);
}
