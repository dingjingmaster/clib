#ifndef CLIB_INTERNAL_PORTABILITY_WAIT_H
#define CLIB_INTERNAL_PORTABILITY_WAIT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
typedef struct
{
    SRWLOCK value;
} CInternalMutex;
typedef struct
{
    CRITICAL_SECTION value;
} CInternalRecursiveMutex;
typedef struct
{
    SRWLOCK value;
} CInternalRWLock;
typedef struct
{
    CONDITION_VARIABLE value;
} CInternalCondition;
#else
#include <pthread.h>
typedef struct
{
    pthread_mutex_t value;
} CInternalMutex;
typedef struct
{
    pthread_mutex_t mutex;
    pthread_cond_t  condition;
    pthread_t       owner;
    uint32_t        depth;
    bool            owned;
} CInternalRecursiveMutex;
typedef struct
{
    pthread_mutex_t mutex;
    pthread_cond_t  condition;
    uint32_t        readers;
    bool            writer;
} CInternalRWLock;
typedef struct
{
    pthread_cond_t value;
} CInternalCondition;
#endif

bool c_internal_mutex_init (CInternalMutex* mutex);
void c_internal_mutex_destroy (CInternalMutex* mutex);
void c_internal_mutex_lock (CInternalMutex* mutex);
bool c_internal_mutex_try_lock (CInternalMutex* mutex);
void c_internal_mutex_unlock (CInternalMutex* mutex);
bool c_internal_recursive_mutex_init (CInternalRecursiveMutex* mutex);
void c_internal_recursive_mutex_destroy (CInternalRecursiveMutex* mutex);
void c_internal_recursive_mutex_lock (CInternalRecursiveMutex* mutex);
bool c_internal_recursive_mutex_try_lock (CInternalRecursiveMutex* mutex);
void c_internal_recursive_mutex_unlock (CInternalRecursiveMutex* mutex);
bool c_internal_rw_lock_init (CInternalRWLock* lock);
void c_internal_rw_lock_destroy (CInternalRWLock* lock);
void c_internal_rw_lock_reader_lock (CInternalRWLock* lock);
bool c_internal_rw_lock_reader_try_lock (CInternalRWLock* lock);
void c_internal_rw_lock_reader_unlock (CInternalRWLock* lock);
void c_internal_rw_lock_writer_lock (CInternalRWLock* lock);
bool c_internal_rw_lock_writer_try_lock (CInternalRWLock* lock);
void c_internal_rw_lock_writer_unlock (CInternalRWLock* lock);
bool c_internal_condition_init (CInternalCondition* condition);
void c_internal_condition_destroy (CInternalCondition* condition);
void c_internal_condition_wait (CInternalCondition* condition, CInternalMutex* mutex);
int  c_internal_condition_wait_timeout (CInternalCondition* condition, CInternalMutex* mutex, uint32_t timeoutMs);
void c_internal_condition_notify_all (CInternalCondition* condition);

#endif
