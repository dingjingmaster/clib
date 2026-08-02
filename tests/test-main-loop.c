#include <clib/context.h>
#include <clib/main-loop.h>
#include <clib/thread.h>

#include <assert.h>

static void stop_loop (void* userData)
{
    assert (c_main_loop_quit ((CMainLoop*)userData));
}

int main (void)
{
    CContext*  context;
    CMainLoop* loop;
    CThread*   thread;

    context = c_context_new ();
    assert (context != NULL);
    loop = c_main_loop_new (context);
    assert (loop != NULL);
    assert (!c_main_loop_free (loop));
    assert (c_context_invoke (context, stop_loop, loop));
    assert (c_main_loop_run (loop));
    assert (c_main_loop_free (loop));
    c_context_free (context);

    context = c_context_new ();
    assert (context != NULL);
    loop = c_main_loop_new (context);
    assert (loop != NULL);
    thread = c_thread_new (stop_loop, loop);
    assert (thread != NULL);
    assert (c_main_loop_run (loop));
    assert (c_thread_join (thread));
    assert (c_thread_free (thread));
    assert (c_main_loop_free (loop));
    assert (c_context_free (context));
    return 0;
}
