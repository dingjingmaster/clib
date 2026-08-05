#include <clib/slist.h>

#include <assert.h>
#include <stdlib.h>

static void destroy_int (void* value)
{
    free (value);
}

static bool equal_int (const void* left, const void* right)
{
    return *(const int*)left == *(const int*)right;
}

int main (void)
{
    CSList* list = c_slist_new (destroy_int);
    int*    first = (int*)malloc (sizeof (*first));
    int*    second = (int*)malloc (sizeof (*second));
    int*    third = (int*)malloc (sizeof (*third));
    int     key = 3;
    assert (list != NULL && first != NULL && second != NULL && third != NULL);
    *first = 1;
    *second = 2;
    *third = 3;
    assert (c_slist_push_back (list, first) == 0 && c_slist_push_front (list, second) == 0);
    assert (c_slist_insert_after (list, c_slist_front_node (list), third) == 0);
    assert (c_slist_size (list) == 3 && *(int*)c_slist_front (list) == 2);
    assert (*(int*)c_slist_nth_data (list, 1) == 3);
    assert (c_slist_nth_node (list, 2) != NULL);
    assert (c_slist_nth_node (list, 3) == NULL);
    assert (c_slist_find_with (list, &key, equal_int) != NULL);
    assert (c_slist_remove (list, first));
    assert (c_slist_size (list) == 2);
    assert (*(int*)c_slist_pop_front (list) == 2);
    free (second);
    assert (c_slist_remove (list, third));
    assert (c_slist_is_empty (list));
    c_slist_free (list);
    return 0;
}
