#include "rw-lock.h"

#include "internal/portability/wait.h"

#include <clib/memory.h>

typedef struct
{
    CInternalRWLock value;
} CRWLockPrivate;

bool c_rw_lock_init (CRWLock* lock)
{
    CRWLockPrivate* privateLock;

    if (lock == NULL)
        return false;
    lock->impl = NULL;
    privateLock = (CRWLockPrivate*)c_malloc (sizeof (*privateLock));
    if (privateLock == NULL || !c_internal_rw_lock_init (&privateLock->value)) {
        c_free (privateLock);
        return false;
    }
    lock->impl = privateLock;
    return true;
}

void c_rw_lock_clear (CRWLock* lock)
{
    CRWLockPrivate* privateLock;

    if (lock == NULL)
        return;
    privateLock = (CRWLockPrivate*)lock->impl;
    if (privateLock != NULL) {
        c_internal_rw_lock_destroy (&privateLock->value);
        c_free (privateLock);
        lock->impl = NULL;
    }
}

void c_rw_lock_reader_lock (CRWLock* lock)
{
    if (lock != NULL && lock->impl != NULL)
        c_internal_rw_lock_reader_lock (&((CRWLockPrivate*)lock->impl)->value);
}

bool c_rw_lock_reader_try_lock (CRWLock* lock)
{
    return lock != NULL && lock->impl != NULL &&
           c_internal_rw_lock_reader_try_lock (&((CRWLockPrivate*)lock->impl)->value);
}

void c_rw_lock_reader_unlock (CRWLock* lock)
{
    if (lock != NULL && lock->impl != NULL)
        c_internal_rw_lock_reader_unlock (&((CRWLockPrivate*)lock->impl)->value);
}

void c_rw_lock_writer_lock (CRWLock* lock)
{
    if (lock != NULL && lock->impl != NULL)
        c_internal_rw_lock_writer_lock (&((CRWLockPrivate*)lock->impl)->value);
}

bool c_rw_lock_writer_try_lock (CRWLock* lock)
{
    return lock != NULL && lock->impl != NULL &&
           c_internal_rw_lock_writer_try_lock (&((CRWLockPrivate*)lock->impl)->value);
}

void c_rw_lock_writer_unlock (CRWLock* lock)
{
    if (lock != NULL && lock->impl != NULL)
        c_internal_rw_lock_writer_unlock (&((CRWLockPrivate*)lock->impl)->value);
}
