#include <clib/hook.h>

static void hook_destroy (void* data)
{
    (void)data;
}

static void hook_call (CHook* hook, void* data, void* userData)
{
    (void)hook;
    (void)data;
    (void)userData;
}

static bool hook_check (CHook* hook, void* data, void* userData)
{
    hook_call (hook, data, userData);
    return true;
}

int main (void)
{
    CHookList* list = c_hook_list_new ();
    CHook*     hook = c_hook_append (list, NULL, hook_destroy, hook_call, NULL);

    (void)c_hook_id (hook);
    (void)c_hook_append_check (list, NULL, hook_destroy, hook_check, NULL);
    (void)c_hook_ref (hook);
    c_hook_unref (hook);
    c_hook_list_invoke (list, false);
    c_hook_list_invoke_check (list, false);
    c_hook_list_free (list);
    (void)hook_check;
    return 0;
}
