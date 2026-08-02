#include "wait.h"

bool c_internal_mutex_init (CInternalMutex* mutex)
{
    InitializeSRWLock (&mutex->value);
    return true;
}

void c_internal_mutex_destroy (CInternalMutex* mutex)
{
    (void)mutex;
}

void c_internal_mutex_lock (CInternalMutex* mutex)
{
    AcquireSRWLockExclusive (&mutex->value);
}

bool c_internal_mutex_try_lock (CInternalMutex* mutex)
{
    return TryAcquireSRWLockExclusive (&mutex->value) != 0;
}

void c_internal_mutex_unlock (CInternalMutex* mutex)
{
    ReleaseSRWLockExclusive (&mutex->value);
}

bool c_internal_recursive_mutex_init (CInternalRecursiveMutex* mutex)
{
    InitializeCriticalSection (&mutex->value);
    return true;
}

void c_internal_recursive_mutex_destroy (CInternalRecursiveMutex* mutex)
{
    DeleteCriticalSection (&mutex->value);
}

void c_internal_recursive_mutex_lock (CInternalRecursiveMutex* mutex)
{
    EnterCriticalSection (&mutex->value);
}

bool c_internal_recursive_mutex_try_lock (CInternalRecursiveMutex* mutex)
{
    return TryEnterCriticalSection (&mutex->value) != 0;
}

void c_internal_recursive_mutex_unlock (CInternalRecursiveMutex* mutex)
{
    LeaveCriticalSection (&mutex->value);
}

bool c_internal_rw_lock_init (CInternalRWLock* lock)
{
    InitializeSRWLock (&lock->value);
    return true;
}

void c_internal_rw_lock_destroy (CInternalRWLock* lock)
{
    (void)lock;
}

void c_internal_rw_lock_reader_lock (CInternalRWLock* lock)
{
    AcquireSRWLockShared (&lock->value);
}

bool c_internal_rw_lock_reader_try_lock (CInternalRWLock* lock)
{
    return TryAcquireSRWLockShared (&lock->value) != 0;
}

void c_internal_rw_lock_reader_unlock (CInternalRWLock* lock)
{
    ReleaseSRWLockShared (&lock->value);
}

void c_internal_rw_lock_writer_lock (CInternalRWLock* lock)
{
    AcquireSRWLockExclusive (&lock->value);
}

bool c_internal_rw_lock_writer_try_lock (CInternalRWLock* lock)
{
    return TryAcquireSRWLockExclusive (&lock->value) != 0;
}

void c_internal_rw_lock_writer_unlock (CInternalRWLock* lock)
{
    ReleaseSRWLockExclusive (&lock->value);
}

bool c_internal_condition_init (CInternalCondition* condition)
{
    InitializeConditionVariable (&condition->value);
    return true;
}

void c_internal_condition_destroy (CInternalCondition* condition)
{
    (void)condition;
}

void c_internal_condition_wait (CInternalCondition* condition, CInternalMutex* mutex)
{
    SleepConditionVariableSRW (&condition->value, &mutex->value, INFINITE, 0);
}

int c_internal_condition_wait_timeout (CInternalCondition* condition, CInternalMutex* mutex, uint32_t timeoutMs)
{
    if (SleepConditionVariableSRW (&condition->value, &mutex->value, (DWORD)timeoutMs, 0))
        return 0;
    if (GetLastError () == ERROR_TIMEOUT)
        return 1;
    return -1;
}

void c_internal_condition_notify_all (CInternalCondition* condition)
{
    WakeAllConditionVariable (&condition->value);
}
