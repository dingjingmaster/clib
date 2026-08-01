#include <clib/hook.h>

#include <stdio.h>

static void print_hook (CHook* hook, void* data, void* userData)
{
    (void)hook;
    (void)userData;
    printf ("hook: %s\n", (const char*)data);
}

static void destroy_data (void* data)
{
    (void)data;
}

int main (void)
{
    CHookList* list = c_hook_list_new ();

    if (list == NULL || c_hook_append (list, (void*)"hello", destroy_data, print_hook, NULL) == NULL ||
        c_hook_list_invoke (list, false) != 0) {
        c_hook_list_free (list);
        return 1;
    }
    c_hook_list_free (list);
    return 0;
}
