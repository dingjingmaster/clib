#include <clib/list.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

static size_t gsDestroyCount;
static size_t gsCopyCount;
static size_t gsCopyFailAt = SIZE_MAX;

static int* new_int (int value)
{
    int* result = (int*)malloc (sizeof (*result));
    if (result != NULL) {
        *result = value;
    }
    return result;
}

static void destroy_int (void* value)
{
    free (value);
    ++gsDestroyCount;
}

static int copy_int (const void* source, void** result, void* userData)
{
    (void)userData;
    if (gsCopyCount++ == gsCopyFailAt) {
        errno = EIO;
        return -1;
    }
    *result = new_int (*(const int*)source);
    if (*result == NULL) {
        errno = ENOMEM;
        return -1;
    }
    return 0;
}

static bool equal_int (const void* left, const void* right)
{
    return *(const int*)left == *(const int*)right;
}

static int compare_int (const void* left, const void* right)
{
    return *(const int*)left - *(const int*)right;
}

static void visit_count (void* value, void* userData)
{
    (void)value;
    ++*(size_t*)userData;
}

static int test_random_model (void)
{
    CList*   list = c_list_new (NULL);
    int      values[2000];
    void*    model[256];
    size_t   modelSize = 0;
    uint32_t state = 0x31415926u;
    size_t   iteration;

    CHECK (list != NULL);
    for (iteration = 0; iteration < 2000; ++iteration) {
        size_t action;
        size_t index;
        void*  value;

        state = state * 1664525u + 1013904223u;
        values[iteration] = (int)state;
        action = state % 6u;
        if (modelSize == 0 || (action == 0 && modelSize < 256)) {
            CHECK (c_list_push_front (list, &values[iteration]) == 0);
            memmove (&model[1], &model[0], modelSize * sizeof (model[0]));
            model[0] = &values[iteration];
            ++modelSize;
        } else if (action == 1 && modelSize < 256) {
            CHECK (c_list_push_back (list, &values[iteration]) == 0);
            model[modelSize++] = &values[iteration];
        } else if (action == 2) {
            CHECK (c_list_pop_front (list) == model[0]);
            --modelSize;
            memmove (&model[0], &model[1], modelSize * sizeof (model[0]));
        } else if (action == 3) {
            CHECK (c_list_pop_back (list) == model[modelSize - 1]);
            --modelSize;
        } else if (action == 4) {
            index = state % modelSize;
            CHECK (c_list_remove (list, model[index]));
            --modelSize;
            memmove (&model[index], &model[index + 1], (modelSize - index) * sizeof (model[0]));
        } else {
            size_t left = 0;
            size_t right = modelSize - 1;
            c_list_reverse (list);
            while (left < right) {
                value = model[left];
                model[left++] = model[right];
                model[right--] = value;
            }
        }
        CHECK (c_list_size (list) == modelSize);
        {
            CListNode* node = c_list_front_node (list);
            size_t     position;
            for (position = 0; position < modelSize; ++position) {
                CHECK (node != NULL && c_list_node_data (node) == model[position]);
                node = c_list_node_next (node);
            }
            CHECK (node == NULL);
            node = c_list_back_node (list);
            for (position = modelSize; position > 0; --position) {
                CHECK (node != NULL && c_list_node_data (node) == model[position - 1]);
                node = c_list_node_previous (node);
            }
            CHECK (node == NULL);
        }
    }
    c_list_free (list);
    return 0;
}

int main (void)
{
    CList*     list = c_list_new (destroy_int);
    CList*     other = c_list_new (destroy_int);
    CList*     copy;
    CListNode* first;
    CListNode* second;
    CListNode* third;
    void*      stolen;
    int        key = 2;
    size_t     destroyBefore;

    CHECK (list != NULL && other != NULL);
    CHECK (c_list_is_empty (list));
    CHECK (c_list_push_back (list, new_int (2)) == 0);
    CHECK (c_list_push_front (list, new_int (1)) == 0);
    first = c_list_front_node (list);
    second = c_list_node_next (first);
    CHECK (c_list_insert_after (list, second, new_int (4)) == 0);
    third = c_list_back_node (list);
    CHECK (c_list_insert_before (list, third, new_int (3)) == 0);
    CHECK (c_list_size (list) == 4);
    CHECK (c_list_node_previous (second) == first);
    CHECK (c_list_node_next (c_list_node_next (second)) == third);
    CHECK (*(int*)c_list_front (list) == 1);
    CHECK (*(int*)c_list_back (list) == 4);
    CHECK (c_list_find_with (list, &key, equal_int) == second);

    errno = 0;
    CHECK (c_list_remove_node (other, second) == -1);
    CHECK (errno == EINVAL);
    stolen = c_list_steal_node (list, second);
    CHECK (*(int*)stolen == 2);
    free (stolen);
    CHECK (gsDestroyCount == 0);
    stolen = c_list_pop_back (list);
    CHECK (*(int*)stolen == 4);
    free (stolen);
    free (c_list_pop_front (list));
    CHECK (c_list_size (list) == 1);
    CHECK (c_list_remove (list, c_list_front (list)));
    CHECK (gsDestroyCount == 1);

    CHECK (c_list_push_back (list, new_int (5)) == 0);
    CHECK (c_list_push_back (list, new_int (6)) == 0);
    c_list_reverse (list);
    CHECK (*(int*)c_list_front (list) == 6);
    CHECK (*(int*)c_list_back (list) == 5);
    CHECK (c_list_ref (list) == list);
    CHECK (c_list_sort (list, compare_int) == 0);
    CHECK (*(int*)c_list_front (list) == 5 && *(int*)c_list_back (list) == 6);
    {
        size_t visited = 0;
        c_list_foreach (list, visit_count, &visited);
        CHECK (visited == 2);
    }
    c_list_unref (list);

    destroyBefore = gsDestroyCount;
    gsCopyCount = 0;
    gsCopyFailAt = 1;
    errno = 0;
    copy = c_list_copy (list, copy_int, NULL, destroy_int);
    CHECK (copy == NULL);
    CHECK (errno == EIO);
    CHECK (gsDestroyCount == destroyBefore + 1);
    gsCopyFailAt = SIZE_MAX;

    c_list_free (list);
    c_list_free (other);
    CHECK (test_random_model () == 0);
    return 0;
}
