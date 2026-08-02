#include "source.h"

#include "internal/portability/atomic.h"

#include <clib/memory.h>

#include <errno.h>

struct _CSource
{
    CContext*             context;
    CSourceFunc           func;
    void*                 userData;
    CInternalAtomicUint32 active;
    CInternalAtomicUint32 refs;
};

static void c_source_release (CSource* source)
{
    if (c_internal_atomic_uint32_fetch_add (&source->refs, UINT32_MAX) == 1) {
        c_free (source);
    }
}

static void c_source_dispatch (void* userData)
{
    CSource* source = (CSource*)userData;
    bool     repeat;

    if (c_internal_atomic_uint32_load (&source->active) == 0) {
        c_source_release (source);
        return;
    }
    repeat = source->func (source->userData);
    if (repeat && c_internal_atomic_uint32_load (&source->active) != 0 &&
        c_context_invoke (source->context, c_source_dispatch, source)) {
        return;
    }
    c_source_release (source);
}

CSource* c_source_new_idle (CContext* context, CSourceFunc func, void* userData)
{
    CSource* source;

    if (context == NULL || func == NULL) {
        errno = EINVAL;
        return NULL;
    }
    source = (CSource*)c_malloc (sizeof (*source));
    if (source == NULL) {
        return NULL;
    }
    source->context = context;
    source->func = func;
    source->userData = userData;
    c_internal_atomic_uint32_init (&source->active, 1);
    c_internal_atomic_uint32_init (&source->refs, 2);
    if (!c_context_invoke (context, c_source_dispatch, source)) {
        c_free (source);
        return NULL;
    }
    return source;
}

bool c_source_destroy (CSource* source)
{
    uint32_t expected = 1;

    if (source == NULL) {
        return true;
    }
    if (!c_internal_atomic_uint32_compare_exchange (&source->active, &expected, 0)) {
        return false;
    }
    c_source_release (source);
    return true;
}
