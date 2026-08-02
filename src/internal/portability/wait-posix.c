#include "wait.h"

#include <errno.h>
#include <sys/time.h>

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

int c_internal_condition_wait_timeout (CInternalCondition* condition, CInternalMutex* mutex, uint32_t timeoutMs)
{
    struct timeval  current;
    struct timespec deadline;
    int             result;

    if (gettimeofday (&current, NULL) != 0)
        return -1;
    deadline.tv_sec = current.tv_sec + (time_t)(timeoutMs / 1000u);
    deadline.tv_nsec = (long)current.tv_usec * 1000L + (long)(timeoutMs % 1000u) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        ++deadline.tv_sec;
        deadline.tv_nsec -= 1000000000L;
    }
    result = pthread_cond_timedwait (&condition->value, &mutex->value, &deadline);
    if (result == 0)
        return 0;
    if (result == ETIMEDOUT)
        return 1;
    return -1;
}

void c_internal_condition_notify_all (CInternalCondition* condition)
{
    pthread_cond_broadcast (&condition->value);
}
