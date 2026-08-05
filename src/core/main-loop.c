#include "main-loop.h"

#include "internal/portability/atomic.h"

#include <clib/memory.h>
#include <clib/time.h>

#include <errno.h>

struct _CMainLoop
{
    CContext*             context;
    CInternalAtomicUint32 refs;
    CInternalAtomicUint32 quit;
    CInternalAtomicUint32 running;
};

static void c_main_loop_wakeup (void* userData)
{
    (void)userData;
}

static void c_main_loop_destroy (CMainLoop* loop)
{
    c_context_unref (loop->context);
    c_free (loop);
}

CMainLoop* c_main_loop_new (CContext* context)
{
    CMainLoop* loop;

    if (context == NULL) {
        errno = EINVAL;
        return NULL;
    }
    loop = (CMainLoop*)c_malloc (sizeof (*loop));
    if (loop == NULL) {
        return NULL;
    }
    loop->context = c_context_ref (context);
    if (loop->context == NULL) {
        c_free (loop);
        return NULL;
    }
    c_internal_atomic_uint32_init (&loop->refs, 1);
    c_internal_atomic_uint32_init (&loop->quit, 0);
    c_internal_atomic_uint32_init (&loop->running, 0);
    return loop;
}

CMainLoop* c_main_loop_ref (CMainLoop* loop)
{
    if (loop == NULL) {
        errno = EINVAL;
        return NULL;
    }
    (void)c_internal_atomic_uint32_fetch_add (&loop->refs, 1);
    return loop;
}

void c_main_loop_unref (CMainLoop* loop)
{
    if (loop == NULL)
        return;
    if (c_internal_atomic_uint32_fetch_add (&loop->refs, UINT32_MAX) == 1)
        c_main_loop_destroy (loop);
}

CContext* c_main_loop_get_context (const CMainLoop* loop)
{
    if (loop == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return loop->context;
}

bool c_main_loop_is_running (const CMainLoop* loop)
{
    if (loop == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_internal_atomic_uint32_load ((CInternalAtomicUint32*)&loop->running) != 0;
}

bool c_main_loop_run (CMainLoop* loop)
{
    if (loop == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_atomic_uint32_store (&loop->running, 1);
    while (c_internal_atomic_uint32_load (&loop->quit) == 0) {
        if (!c_context_iteration (loop->context, true)) {
            c_internal_atomic_uint32_store (&loop->running, 0);
            return false;
        }
    }
    c_internal_atomic_uint32_store (&loop->running, 0);
    return true;
}

int c_main_loop_run_timeout (CMainLoop* loop, uint32_t timeoutMs)
{
    int64_t  start;
    int64_t  now;
    int64_t  deadline;
    int64_t  remaining;
    uint32_t remainingMs;

    if (loop == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_internal_atomic_uint32_load (&loop->quit) != 0)
        return 0;
    c_internal_atomic_uint32_store (&loop->running, 1);
    if (timeoutMs == 0) {
        if (c_context_iteration_timeout (loop->context, 0)) {
            c_internal_atomic_uint32_store (&loop->running, 0);
            if (c_internal_atomic_uint32_load (&loop->quit) != 0)
                return 0;
            errno = ETIMEDOUT;
            return -1;
        }
        c_internal_atomic_uint32_store (&loop->running, 0);
        if (c_internal_atomic_uint32_load (&loop->quit) != 0)
            return 0;
        if (errno == ETIMEDOUT)
            return -1;
        return -1;
    }
    if (c_time_monotonic_us (&start) != 0) {
        c_internal_atomic_uint32_store (&loop->running, 0);
        return -1;
    }
    deadline = start + (int64_t)timeoutMs * 1000;
    while (c_internal_atomic_uint32_load (&loop->quit) == 0) {
        if (c_time_monotonic_us (&now) != 0) {
            c_internal_atomic_uint32_store (&loop->running, 0);
            return -1;
        }
        if (now >= deadline) {
            c_internal_atomic_uint32_store (&loop->running, 0);
            errno = ETIMEDOUT;
            return -1;
        }
        remaining = deadline - now;
        remainingMs = (uint32_t)((remaining + 999) / 1000);
        if (!c_context_iteration_timeout (loop->context, remainingMs)) {
            c_internal_atomic_uint32_store (&loop->running, 0);
            if (c_internal_atomic_uint32_load (&loop->quit) != 0)
                return 0;
            return -1;
        }
    }
    c_internal_atomic_uint32_store (&loop->running, 0);
    return 0;
}

bool c_main_loop_quit (CMainLoop* loop)
{
    if (loop == NULL) {
        errno = EINVAL;
        return false;
    }
    c_internal_atomic_uint32_store (&loop->quit, 1);
    return c_context_invoke (loop->context, c_main_loop_wakeup, NULL);
}

bool c_main_loop_free (CMainLoop* loop)
{
    if (loop == NULL) {
        return true;
    }
    if (c_internal_atomic_uint32_load (&loop->quit) == 0) {
        errno = EBUSY;
        return false;
    }
    c_main_loop_unref (loop);
    return true;
}
