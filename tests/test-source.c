#include <clib/context.h>
#include <clib/source.h>

#include <assert.h>

static bool repeat_three_times (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return *count < 3;
}

static bool unexpected (void* userData)
{
    int* count = (int*)userData;

    ++*count;
    return false;
}

int main (void)
{
    CContext* context;
    CSource*  source;
    int       count = 0;

    context = c_context_new ();
    assert (context != NULL);
    source = c_source_new_idle (context, repeat_three_times, &count);
    assert (source != NULL);
    assert (c_context_iteration (context, false));
    assert (c_context_iteration (context, false));
    assert (c_context_iteration (context, false));
    assert (count == 3);
    assert (c_source_destroy (source));
    assert (c_source_destroy (NULL));
    source = c_source_new_timeout (context, 1, unexpected, &count);
    assert (source != NULL);
    assert (c_context_iteration (context, true));
    assert (count == 4);
    assert (c_source_destroy (source));
    source = c_source_new_timeout (context, 20, unexpected, &count);
    assert (source != NULL);
    assert (c_source_destroy (source));
    assert (!c_context_iteration (context, false));
    source = c_source_new_idle (context, unexpected, &count);
    assert (source != NULL);
    assert (c_source_destroy (source));
    assert (c_context_iteration (context, false));
    assert (count == 4);
    assert (c_context_free (context));
    return 0;
}
