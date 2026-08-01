#include <clib/hook.h>

#include <assert.h>

typedef struct
{
    CHookList* list;
    uint64_t   secondId;
    int        calls;
    int        destroys;
    bool       nested;
} TestContext;

static void destroy_data (void* data)
{
    ++*(int*)data;
}

static void test_call (CHook* hook, void* data, void* userData)
{
    TestContext* context = (TestContext*)userData;

    (void)hook;
    (void)data;
    ++context->calls;
}

static void test_reentrant_call (CHook* hook, void* data, void* userData)
{
    TestContext* context = (TestContext*)userData;

    (void)data;
    ++context->calls;
    if (!context->nested) {
        context->nested = true;
        assert (c_hook_list_invoke (context->list, false) == 0);
        assert (c_hook_list_invoke (context->list, true) == 0);
    }
    assert (c_hook_id (hook) != 0);
}

static void test_remove_next (CHook* hook, void* data, void* userData)
{
    TestContext* context = (TestContext*)userData;

    (void)hook;
    (void)data;
    ++context->calls;
    assert (c_hook_destroy (context->list, context->secondId) == 0);
}

static bool test_check (CHook* hook, void* data, void* userData)
{
    TestContext* context = (TestContext*)userData;

    (void)hook;
    (void)data;
    ++context->calls;
    return false;
}

int main (void)
{
    CHookList*  list = c_hook_list_new ();
    TestContext context = {0};
    CHook*      hook;
    CHook*      second;
    int         destroyCount = 0;

    assert (list != NULL);
    context.list = list;
    hook = c_hook_append (list, &destroyCount, destroy_data, test_call, &context);
    assert (hook != NULL);
    assert (c_hook_id (hook) != 0);
    assert (c_hook_list_invoke (list, false) == 0);
    assert (context.calls == 1);
    assert (c_hook_ref (hook) == hook);
    assert (c_hook_destroy (list, c_hook_id (hook)) == 0);
    assert (destroyCount == 0);
    c_hook_unref (hook);
    assert (destroyCount == 1);
    c_hook_list_free (list);

    list = c_hook_list_new ();
    context = (TestContext){0};
    context.list = list;
    hook = c_hook_append (list, NULL, NULL, test_remove_next, &context);
    second = c_hook_append (list, NULL, NULL, test_call, &context);
    context.secondId = c_hook_id (second);
    assert (hook != NULL && second != NULL);
    assert (c_hook_list_invoke (list, false) == 0);
    assert (context.calls == 1);
    c_hook_list_free (list);

    list = c_hook_list_new ();
    context = (TestContext){0};
    context.list = list;
    assert (c_hook_append (list, NULL, NULL, test_reentrant_call, &context) != NULL);
    assert (c_hook_list_invoke (list, false) == 0);
    assert (context.calls == 2);
    c_hook_list_free (list);

    list = c_hook_list_new ();
    context = (TestContext){0};
    context.list = list;
    assert (c_hook_append_check (list, NULL, NULL, test_check, &context) != NULL);
    assert (c_hook_list_invoke_check (list, false) == 0);
    assert (context.calls == 1);
    assert (c_hook_list_invoke_check (list, false) == 0);
    assert (context.calls == 1);
    c_hook_list_free (list);
    return 0;
}
