#include <clib/slist.h>

#include <assert.h>
#include <stdlib.h>

static void destroy_int (void* value)
{
    free (value);
}

int main (void)
{
    CSList* list = c_slist_new (destroy_int);
    int*    first = (int*)malloc (sizeof (*first));
    int*    second = (int*)malloc (sizeof (*second));
    assert (list != NULL && first != NULL && second != NULL);
    *first = 1;
    *second = 2;
    assert (c_slist_push_back (list, first) == 0 && c_slist_push_front (list, second) == 0);
    assert (c_slist_size (list) == 2 && *(int*)c_slist_front (list) == 2);
    assert (c_slist_remove (list, first));
    assert (c_slist_size (list) == 1);
    assert (*(int*)c_slist_pop_front (list) == 2);
    free (second);
    assert (c_slist_is_empty (list));
    c_slist_free (list);
    return 0;
}
