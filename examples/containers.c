#include <clib/clib.h>

#include <stdio.h>

int main (void)
{
    int     values[] = {1, 2, 3, 4};
    CArray* numbers = c_array_new (sizeof (values[0]), NULL);
    CList*  pending = c_list_new (c_free);
    CQueue* ready = c_queue_new (c_free);
    char*   task = NULL;
    int     result = 1;

    if (numbers == NULL || pending == NULL || ready == NULL) {
        goto cleanup;
    }
    if (c_array_append (numbers, values, sizeof (values) / sizeof (values[0])) != 0) {
        goto cleanup;
    }
    task = c_strdup ("render-frame");
    if (task == NULL || c_list_push_back (pending, task) != 0) {
        c_free (task);
        goto cleanup;
    }
    task = c_list_pop_front (pending);
    if (c_queue_push_back (ready, task) != 0) {
        c_free (task);
        goto cleanup;
    }
    task = NULL;

    printf ("%zu numbers, next task: %s\n", c_array_size (numbers), (const char*)c_queue_peek_front (ready));
    result = 0;

cleanup:
    c_free (task);
    c_queue_free (ready);
    c_list_free (pending);
    c_array_free (numbers);
    return result;
}
