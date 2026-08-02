#include "wait.h"

bool c_internal_mutex_init (CInternalMutex* mutex)
{
    InitializeCriticalSection (&mutex->value);
    return true;
}

void c_internal_mutex_destroy (CInternalMutex* mutex)
{
    DeleteCriticalSection (&mutex->value);
}

void c_internal_mutex_lock (CInternalMutex* mutex)
{
    EnterCriticalSection (&mutex->value);
}

void c_internal_mutex_unlock (CInternalMutex* mutex)
{
    LeaveCriticalSection (&mutex->value);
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
    SleepConditionVariableCS (&condition->value, &mutex->value, INFINITE);
}

int c_internal_condition_wait_timeout (CInternalCondition* condition, CInternalMutex* mutex, uint32_t timeoutMs)
{
    if (SleepConditionVariableCS (&condition->value, &mutex->value, (DWORD)timeoutMs))
        return 0;
    if (GetLastError () == ERROR_TIMEOUT)
        return 1;
    return -1;
}

void c_internal_condition_notify_all (CInternalCondition* condition)
{
    WakeAllConditionVariable (&condition->value);
}
