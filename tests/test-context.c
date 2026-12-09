#include <clib/context.h>

#include <assert.h>
#include <errno.h>

#if !defined(_WIN32)
#include <unistd.h>
#endif

static void increment (void* userData)
{
    int* value = (int*)userData;

    ++*value;
}

static void increment_destroy (void* userData)
{
    int* value = (int*)userData;

    ++*value;
}

typedef struct
{
    int* values;
    int  length;
} Order;

typedef struct
{
    Order* order;
    int    value;
} RecordArg;

static void record (void* userData)
{
    RecordArg* argument = (RecordArg*)userData;

    argument->order->values[argument->order->length++] = argument->value;
}

static bool generic_source_query (void* userData, int64_t* timeoutUs, bool* ready)
{
    (void)userData;
    *timeoutUs = -1;
    *ready = false;
    return true;
}

static bool generic_source_dispatch (void* userData)
{
    (void)userData;
    return false;
}

static bool generic_source_poll (void* userData, CPollFd* pollFd)
{
    pollFd->handle = *(intptr_t*)userData;
    pollFd->events = C_POLL_IN;
    pollFd->revents = 0;
    return true;
}

static void generic_source_ref (void* userData)
{
    (void)userData;
}

static void generic_source_unref (void* userData)
{
    (void)userData;
}

static int custom_context_poll (CPollFd* fds, size_t count, uint32_t timeoutMs, void* userData)
{
    int* calls = (int*)userData;

    assert (fds != NULL && count == 1 && timeoutMs == 7);
    ++*calls;
    return 0;
}

typedef struct
{
    CContext* context;
    int       count;
} InterruptedPoll;

static int interrupt_context_poll (CPollFd* fds, size_t count, uint32_t timeoutMs, void* userData)
{
    InterruptedPoll* state = (InterruptedPoll*)userData;

    (void)fds;
    (void)count;
    (void)timeoutMs;
    assert (c_context_invoke (state->context, increment, &state->count));
    errno = EINTR;
    return -1;
}

int main (void)
{
    CContext* context;
    int       value = 0;
    int       orderValues[3] = {0, 0, 0};
    Order     order = {orderValues, 0};
    RecordArg first = {&order, 1};
    RecordArg high = {&order, 2};
    RecordArg last = {&order, 3};
    int       pollCalls = 0;
    int       destroyCount = 0;
    int64_t   contextTime;

    context = c_context_new ();
    assert (context != NULL);
    assert (c_context_default () != NULL && c_context_default () == c_context_default ());
    assert (c_context_ref (context) == context);
    c_context_unref (context);
    assert (c_context_ref_thread_default () == c_context_default ());
    c_context_unref (c_context_default ());
    errno = 0;
    assert (c_context_invoke (context, NULL, NULL) == false && errno == EINVAL);
    errno = 0;
    assert (c_context_handle (NULL) == (intptr_t)-1 && errno == EINVAL);
    errno = 0;
    assert (c_context_poll (context, NULL, 1, 0) == -1 && errno == EINVAL);
    errno = 0;
    assert (!c_context_pending (NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_context_is_owner (NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_context_is_closed (NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_context_wakeup (NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_context_close (NULL) && errno == EINVAL);
    assert (c_context_get_thread_default () == NULL);
    assert (c_context_push_thread_default (context));
    assert (c_context_get_thread_default () == context);
    assert (c_context_ref_thread_default () == context);
    c_context_unref (context);
    {
        CContext* other = c_context_new ();

        assert (other != NULL);
        errno = 0;
        assert (!c_context_pop_thread_default (other) && errno == EINVAL && c_context_get_thread_default () == context);
        assert (c_context_free (other));
    }
    assert (c_context_pop_thread_default (context));
    assert (c_context_get_thread_default () == NULL);
    assert (c_context_handle (context) != (intptr_t)-1);
    assert (c_context_wakeup (context));
    assert (!c_context_pending (context));
    assert (c_context_set_poll_func (context, custom_context_poll, &pollCalls));
    assert (c_context_poll (context, NULL, 0, 7) == 0 && pollCalls == 1);
    {
        InterruptedPoll state = {context, 0};

        assert (c_context_set_poll_func (context, interrupt_context_poll, &state));
        assert (c_context_iteration (context, true));
        assert (state.count == 1);
        assert (c_context_iteration_timeout (context, 100));
        assert (state.count == 2);
        assert (c_context_set_poll_func (context, NULL, NULL));
    }
#if !defined(_WIN32)
    {
        int     descriptors[2];
        CPollFd pollFd = {0};

        assert (pipe (descriptors) == 0);
        pollFd.handle = descriptors[0];
        pollFd.revents = C_POLL_IN;
        assert (c_context_poll (context, &pollFd, 1, 0) == 0 && pollFd.revents == 0);
        pollFd.events = C_POLL_IN;
        assert (write (descriptors[1], "x", 1) == 1);
        assert (c_context_poll (context, &pollFd, 1, 100) == 1 && (pollFd.revents & C_POLL_IN) != 0);
        close (descriptors[0]);
        close (descriptors[1]);
    }
#endif
    errno = 0;
    assert (!c_context_release (context) && errno == EPERM);
    assert (c_context_acquire (context));
    assert (c_context_is_owner (context));
    errno = 0;
    assert (!c_context_acquire (context) && errno == EBUSY);
    assert (c_context_release (context));
    assert (!c_context_is_owner (context));
    errno = 0;
    assert (!c_context_release (context) && errno == EPERM);
    assert (!c_context_is_closed (context));
    assert (!c_context_iteration (context, false));
    errno = 0;
    assert (!c_context_iteration_timeout (context, 0) && errno == ETIMEDOUT);
    errno = 0;
    assert (!c_context_iteration_timeout (context, 5) && errno == ETIMEDOUT);
    assert (c_context_invoke (context, increment, &value));
    assert (c_context_pending (context));
    assert (c_context_iteration (context, false));
    assert (value == 1);
    assert (c_context_invoke_full (context, 0, increment, &value, increment_destroy, &destroyCount));
    assert (c_context_iteration (context, false));
    assert (value == 2 && destroyCount == 1);
    assert (c_context_invoke (context, increment, &value));
    assert (c_context_invoke (context, increment, &value));
    assert (c_context_iteration (context, false));
    assert (c_context_poll (context, NULL, 0, 100) == 0);
    assert (c_context_iteration (context, false));
    assert (value == 4);
    assert (c_context_invoke (context, increment, &value));
    assert (c_context_iteration_timeout (context, 0));
    assert (value == 5);
    assert (c_context_get_time (context, &contextTime) && contextTime > 0);
    assert (!c_context_pending (context));
    assert (c_context_invoke_priority (context, 10, record, &first));
    assert (c_context_invoke_priority (context, -10, record, &high));
    assert (c_context_invoke_priority (context, 10, record, &last));
    assert (c_context_iteration (context, false));
    assert (c_context_iteration (context, false));
    assert (c_context_iteration (context, false));
    assert (orderValues[0] == 2);
    assert (orderValues[1] == 1);
    assert (orderValues[2] == 3);
    {
        int     priority;
        bool    ready;
        int64_t timeoutUs;
        size_t  required;
        CPollFd fds[4];

        assert (c_context_prepare (context, &priority, &ready, &timeoutUs));
        assert (!ready && priority == 0);
        assert (c_context_query (context, priority, &timeoutUs, fds, 4, &required) >= 1 && required >= 1);
        assert (c_context_check (context, priority, fds, required < 4 ? required : 4, &ready));
        assert (!ready);
        assert (!c_context_dispatch (context));
    }
#if !defined(_WIN32)
    {
        int       descriptors[2];
        intptr_t  handle;
        CPollFd   fds[3];
        size_t    required;
        int64_t   timeoutUs;

        assert (pipe (descriptors) == 0);
        handle = descriptors[0];
        assert (c_context_source_register_full (context, &handle, generic_source_query,
                                                generic_source_dispatch, generic_source_poll,
                                                generic_source_ref, generic_source_unref));
        assert (c_context_query (context, 0, &timeoutUs, fds, 3, &required) == 2);
        assert (required == 2 && fds[1].handle == handle && fds[1].events == C_POLL_IN);
        assert (c_context_source_unregister (context, &handle));
        close (descriptors[0]);
        close (descriptors[1]);
    }
#endif
    assert (c_context_close (context));
    assert (c_context_is_closed (context));
    errno = 0;
    assert (!c_context_invoke (context, increment, &value));
    assert (errno == EPIPE);
    assert (c_context_close (context));
    assert (c_context_free (context));
    assert (value == 5);
    context = c_context_new ();
    assert (context != NULL);
    destroyCount = 0;
    assert (c_context_invoke_full (context, 0, increment, &value, increment_destroy, &destroyCount));
    assert (c_context_free (context));
    assert (destroyCount == 1);
    return 0;
}
