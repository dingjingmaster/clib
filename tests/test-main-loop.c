#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX nanosleep declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include <clib/context.h>
#include <clib/main-loop.h>
#include <clib/thread.h>

#include <assert.h>
#include <errno.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <time.h>
#endif

static void wait_milliseconds (unsigned int milliseconds)
{
#if defined(_WIN32)
    Sleep (milliseconds);
#else
    struct timespec delay = {(time_t)(milliseconds / 1000), (long)(milliseconds % 1000) * 1000000L};

    (void)nanosleep (&delay, NULL);
#endif
}

static void stop_loop (void* userData)
{
    assert (c_main_loop_quit ((CMainLoop*)userData));
}

static void delayed_stop_loop (void* userData)
{
    wait_milliseconds (5);
    stop_loop (userData);
}

int main (void)
{
    CContext*  context;
    CMainLoop* loop;
    CThread*   thread;

    errno = 0;
    assert (c_main_loop_new (NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert (!c_main_loop_run (NULL) && errno == EINVAL);
    errno = 0;
    assert (c_main_loop_run_timeout (NULL, 0) == -1 && errno == EINVAL);
    errno = 0;
    assert (!c_main_loop_quit (NULL) && errno == EINVAL);
    assert (c_main_loop_free (NULL));
    context = c_context_new ();
    assert (context != NULL);
    loop = c_main_loop_new (context);
    assert (loop != NULL);
    assert (c_main_loop_get_context (loop) == context);
    assert (!c_main_loop_is_running (loop));
    assert (c_main_loop_ref (loop) == loop);
    c_main_loop_unref (loop);
    errno = 0;
    assert (!c_main_loop_free (loop));
    assert (errno == EBUSY);
    assert (c_context_invoke (context, stop_loop, loop));
    assert (c_main_loop_run (loop));
    assert (!c_main_loop_is_running (loop));
    assert (c_main_loop_free (loop));
    c_context_free (context);

    context = c_context_new ();
    assert (context != NULL);
    loop = c_main_loop_new (context);
    assert (loop != NULL);
    errno = 0;
    assert (c_main_loop_run_timeout (loop, 0) == -1 && errno == ETIMEDOUT);
    errno = 0;
    assert (c_main_loop_run_timeout (loop, 5) == -1 && errno == ETIMEDOUT);
    assert (c_context_invoke (context, stop_loop, loop));
    assert (c_main_loop_run_timeout (loop, 0) == 0);
    assert (c_main_loop_free (loop));
    assert (c_context_free (context));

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

    context = c_context_new ();
    assert (context != NULL);
    loop = c_main_loop_new (context);
    assert (loop != NULL);
    thread = c_thread_new (delayed_stop_loop, loop);
    assert (thread != NULL);
    assert (c_main_loop_run_timeout (loop, 100) == 0);
    assert (c_thread_join (thread));
    assert (c_thread_free (thread));
    assert (c_main_loop_free (loop));
    assert (c_context_free (context));
    return 0;
}
