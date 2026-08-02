#include <clib/context.h>

#include <assert.h>

static void increment (void* userData)
{
    int* value = (int*)userData;

    ++*value;
}

int main (void)
{
    CContext* context;
    int       value = 0;

    context = c_context_new ();
    assert (context != NULL);
    assert (!c_context_pending (context));
    assert (!c_context_iteration (context, false));
    assert (c_context_invoke (context, increment, &value));
    assert (c_context_pending (context));
    assert (c_context_iteration (context, false));
    assert (value == 1);
    assert (!c_context_pending (context));
    assert (c_context_invoke (context, increment, &value));
    assert (c_context_free (context));
    assert (value == 1);
    return 0;
}
