#include "cond.h"

#include "internal/portability/wait.h"

#include <clib/memory.h>

typedef struct
{
    CInternalCondition value;
} CCondPrivate;

bool c_cond_init (CCond* condition)
{
    CCondPrivate* privateCondition;

    if (condition == NULL)
        return false;
    condition->impl = NULL;
    privateCondition = (CCondPrivate*)c_malloc (sizeof (*privateCondition));
    if (privateCondition == NULL || !c_internal_condition_init (&privateCondition->value)) {
        c_free (privateCondition);
        return false;
    }
    condition->impl = privateCondition;
    return true;
}

void c_cond_clear (CCond* condition)
{
    CCondPrivate* privateCondition;

    if (condition == NULL)
        return;
    privateCondition = (CCondPrivate*)condition->impl;
    if (privateCondition != NULL) {
        c_internal_condition_destroy (&privateCondition->value);
        c_free (privateCondition);
        condition->impl = NULL;
    }
}

bool c_cond_wait (CCond* condition, CMutex* mutex)
{
    if (condition == NULL || condition->impl == NULL || mutex == NULL || mutex->impl == NULL)
        return false;
    c_internal_condition_wait (&((CCondPrivate*)condition->impl)->value, (CInternalMutex*)mutex->impl);
    return true;
}

int c_cond_wait_timeout (CCond* condition, CMutex* mutex, uint32_t timeoutMs)
{
    if (condition == NULL || condition->impl == NULL || mutex == NULL || mutex->impl == NULL)
        return -1;
    return c_internal_condition_wait_timeout (&((CCondPrivate*)condition->impl)->value, (CInternalMutex*)mutex->impl,
                                              timeoutMs);
}

void c_cond_notify_all (CCond* condition)
{
    if (condition != NULL && condition->impl != NULL)
        c_internal_condition_notify_all (&((CCondPrivate*)condition->impl)->value);
}
