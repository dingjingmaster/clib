#include "main-loop.h"

#include "internal/portability/atomic.h"

#include <clib/memory.h>

#include <errno.h>

struct _CMainLoop
{
    CContext*             context;
    CInternalAtomicUint32 quit;
};

static void c_main_loop_wakeup (void* userData)
{
    (void)userData;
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
    loop->context = context;
    c_internal_atomic_uint32_init (&loop->quit, 0);
    return loop;
}

bool c_main_loop_run (CMainLoop* loop)
{
    if (loop == NULL) {
        errno = EINVAL;
        return false;
    }
    while (c_internal_atomic_uint32_load (&loop->quit) == 0) {
        if (!c_context_iteration (loop->context, true)) {
            return false;
        }
    }
    return true;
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
    c_free (loop);
    return true;
}
