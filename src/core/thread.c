#include "thread.h"

#include "internal/portability/tls.h"

#include <stdint.h>

static C_INTERNAL_THREAD_LOCAL uint8_t gsThreadIdentity;

CThreadId c_thread_self (void)
{
    return (CThreadId)(uintptr_t)&gsThreadIdentity;
}

bool c_thread_equal (CThreadId left, CThreadId right)
{
    return left == right;
}
