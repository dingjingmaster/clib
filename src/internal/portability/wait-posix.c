#include "wait.h"

bool c_internal_mutex_init (CInternalMutex* mutex)
{
    return pthread_mutex_init (&mutex->value, NULL) == 0;
}

void c_internal_mutex_destroy (CInternalMutex* mutex)
{
    pthread_mutex_destroy (&mutex->value);
}

void c_internal_mutex_lock (CInternalMutex* mutex)
{
    pthread_mutex_lock (&mutex->value);
}

void c_internal_mutex_unlock (CInternalMutex* mutex)
{
    pthread_mutex_unlock (&mutex->value);
}

bool c_internal_condition_init (CInternalCondition* condition)
{
    return pthread_cond_init (&condition->value, NULL) == 0;
}

void c_internal_condition_destroy (CInternalCondition* condition)
{
    pthread_cond_destroy (&condition->value);
}

void c_internal_condition_wait (CInternalCondition* condition, CInternalMutex* mutex)
{
    pthread_cond_wait (&condition->value, &mutex->value);
}

void c_internal_condition_notify_all (CInternalCondition* condition)
{
    pthread_cond_broadcast (&condition->value);
}
