#ifndef CLIB_INTERNAL_PORTABILITY_WAIT_H
#define CLIB_INTERNAL_PORTABILITY_WAIT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
typedef struct
{
    CRITICAL_SECTION value;
} CInternalMutex;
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
    pthread_cond_t value;
} CInternalCondition;
#endif

bool c_internal_mutex_init (CInternalMutex* mutex);
void c_internal_mutex_destroy (CInternalMutex* mutex);
void c_internal_mutex_lock (CInternalMutex* mutex);
void c_internal_mutex_unlock (CInternalMutex* mutex);
bool c_internal_condition_init (CInternalCondition* condition);
void c_internal_condition_destroy (CInternalCondition* condition);
void c_internal_condition_wait (CInternalCondition* condition, CInternalMutex* mutex);
int  c_internal_condition_wait_timeout (CInternalCondition* condition, CInternalMutex* mutex, uint32_t timeoutMs);
void c_internal_condition_notify_all (CInternalCondition* condition);

#endif
