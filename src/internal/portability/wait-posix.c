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

bool c_internal_mutex_try_lock (CInternalMutex* mutex)
{
    return pthread_mutex_trylock (&mutex->value) == 0;
}

void c_internal_mutex_unlock (CInternalMutex* mutex)
{
    pthread_mutex_unlock (&mutex->value);
}

bool c_internal_recursive_mutex_init (CInternalRecursiveMutex* mutex)
{
    if (pthread_mutex_init (&mutex->mutex, NULL) != 0)
        return false;
    if (pthread_cond_init (&mutex->condition, NULL) != 0) {
        pthread_mutex_destroy (&mutex->mutex);
        return false;
    }
    mutex->depth = 0;
    mutex->owned = false;
    return true;
}

void c_internal_recursive_mutex_destroy (CInternalRecursiveMutex* mutex)
{
    pthread_cond_destroy (&mutex->condition);
    pthread_mutex_destroy (&mutex->mutex);
}

void c_internal_recursive_mutex_lock (CInternalRecursiveMutex* mutex)
{
    pthread_t self = pthread_self ();
    pthread_mutex_lock (&mutex->mutex);
    if (mutex->owned && pthread_equal (mutex->owner, self)) {
        ++mutex->depth;
    } else {
        while (mutex->owned)
            pthread_cond_wait (&mutex->condition, &mutex->mutex);
        mutex->owner = self;
        mutex->depth = 1;
        mutex->owned = true;
    }
    pthread_mutex_unlock (&mutex->mutex);
}

bool c_internal_recursive_mutex_try_lock (CInternalRecursiveMutex* mutex)
{
    pthread_t self = pthread_self ();
    bool      result = false;
    pthread_mutex_lock (&mutex->mutex);
    if (!mutex->owned) {
        mutex->owner = self;
        mutex->depth = 1;
        mutex->owned = true;
        result = true;
    } else if (pthread_equal (mutex->owner, self)) {
        ++mutex->depth;
        result = true;
    }
    pthread_mutex_unlock (&mutex->mutex);
    return result;
}

void c_internal_recursive_mutex_unlock (CInternalRecursiveMutex* mutex)
{
    pthread_mutex_lock (&mutex->mutex);
    if (mutex->owned && pthread_equal (mutex->owner, pthread_self ())) {
        --mutex->depth;
        if (mutex->depth == 0) {
            mutex->owned = false;
            pthread_cond_signal (&mutex->condition);
        }
    }
    pthread_mutex_unlock (&mutex->mutex);
}

bool c_internal_rw_lock_init (CInternalRWLock* lock)
{
    if (pthread_mutex_init (&lock->mutex, NULL) != 0)
        return false;
    if (pthread_cond_init (&lock->condition, NULL) != 0) {
        pthread_mutex_destroy (&lock->mutex);
        return false;
    }
    lock->readers = 0;
    lock->writer = false;
    return true;
}

void c_internal_rw_lock_destroy (CInternalRWLock* lock)
{
    pthread_cond_destroy (&lock->condition);
    pthread_mutex_destroy (&lock->mutex);
}

void c_internal_rw_lock_reader_lock (CInternalRWLock* lock)
{
    pthread_mutex_lock (&lock->mutex);
    while (lock->writer)
        pthread_cond_wait (&lock->condition, &lock->mutex);
    ++lock->readers;
    pthread_mutex_unlock (&lock->mutex);
}

bool c_internal_rw_lock_reader_try_lock (CInternalRWLock* lock)
{
    bool result;
    pthread_mutex_lock (&lock->mutex);
    result = !lock->writer;
    if (result)
        ++lock->readers;
    pthread_mutex_unlock (&lock->mutex);
    return result;
}

void c_internal_rw_lock_reader_unlock (CInternalRWLock* lock)
{
    pthread_mutex_lock (&lock->mutex);
    if (lock->readers > 0)
        --lock->readers;
    if (lock->readers == 0)
        pthread_cond_broadcast (&lock->condition);
    pthread_mutex_unlock (&lock->mutex);
}

void c_internal_rw_lock_writer_lock (CInternalRWLock* lock)
{
    pthread_mutex_lock (&lock->mutex);
    while (lock->writer || lock->readers != 0)
        pthread_cond_wait (&lock->condition, &lock->mutex);
    lock->writer = true;
    pthread_mutex_unlock (&lock->mutex);
}

bool c_internal_rw_lock_writer_try_lock (CInternalRWLock* lock)
{
    bool result;
    pthread_mutex_lock (&lock->mutex);
    result = !lock->writer && lock->readers == 0;
    if (result)
        lock->writer = true;
    pthread_mutex_unlock (&lock->mutex);
    return result;
}

void c_internal_rw_lock_writer_unlock (CInternalRWLock* lock)
{
    pthread_mutex_lock (&lock->mutex);
    lock->writer = false;
    pthread_cond_broadcast (&lock->condition);
    pthread_mutex_unlock (&lock->mutex);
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
