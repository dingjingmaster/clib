#include <clib/forward-list.h>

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
static size_t gsVisitCount;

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
    int* copy;

    (void)userData;
    if (gsCopyCount++ == gsCopyFailAt) {
        errno = EIO;
        return -1;
    }
    copy = new_int (*(const int*)source);
    if (copy == NULL) {
        errno = ENOMEM;
        return -1;
    }
    *result = copy;
    return 0;
}

static bool equal_int (const void* left, const void* right)
{
    return *(const int*)left == *(const int*)right;
}

static void visit_int (void* value, void* userData)
{
    int* sum = (int*)userData;

    *sum += *(int*)value;
    ++gsVisitCount;
}

static int test_random_model (void)
{
    CForwardList* list = c_forward_list_new (NULL);
    int           values[2000];
    void*         model[256];
    size_t        modelSize = 0;
    uint32_t      state = 0x13579bdfu;
    size_t        iteration;

    CHECK (list != NULL);
    for (iteration = 0; iteration < 2000; ++iteration) {
        size_t action;
        size_t index;

        state = state * 1664525u + 1013904223u;
        values[iteration] = (int)state;
        action = state & 3u;
        if (modelSize != 0 && iteration % 17 == 0) {
            size_t left = 0;
            size_t right = modelSize - 1;

            c_forward_list_reverse (list);
            while (left < right) {
                void* value = model[left];

                model[left] = model[right];
                model[right] = value;
                ++left;
                --right;
            }
        } else if (modelSize == 0 || (action == 0 && modelSize < 256)) {
            CHECK (c_forward_list_push_front (list, &values[iteration]) == 0);
            memmove (&model[1], &model[0], modelSize * sizeof (model[0]));
            model[0] = &values[iteration];
            ++modelSize;
        } else if (action == 1 && modelSize < 256) {
            CHECK (c_forward_list_push_back (list, &values[iteration]) == 0);
            model[modelSize++] = &values[iteration];
        } else if (action == 2) {
            CHECK (c_forward_list_pop_front (list) == model[0]);
            --modelSize;
            memmove (&model[0], &model[1], modelSize * sizeof (model[0]));
        } else {
            index = state % modelSize;
            CHECK (c_forward_list_remove (list, model[index]));
            --modelSize;
            memmove (&model[index], &model[index + 1], (modelSize - index) * sizeof (model[0]));
        }
        CHECK (c_forward_list_size (list) == modelSize);
        {
            CForwardListNode* node = c_forward_list_front_node (list);
            size_t            position;

            for (position = 0; position < modelSize; ++position) {
                CHECK (node != NULL);
                CHECK (c_forward_list_node_data (node) == model[position]);
                node = c_forward_list_node_next (node);
            }
            CHECK (node == NULL);
        }
    }
    c_forward_list_free (list);
    return 0;
}

static int test_copy_rollback (void)
{
    CForwardList* list = c_forward_list_new (destroy_int);
    CForwardList* copy;
    size_t        destroyBefore;

    CHECK (list != NULL);
    CHECK (c_forward_list_push_back (list, new_int (10)) == 0);
    CHECK (c_forward_list_push_back (list, new_int (11)) == 0);
    CHECK (c_forward_list_push_back (list, new_int (12)) == 0);

    destroyBefore = gsDestroyCount;
    gsCopyCount = 0;
    gsCopyFailAt = 1;
    errno = 0;
    copy = c_forward_list_copy (list, copy_int, NULL, destroy_int);
    CHECK (copy == NULL);
    CHECK (errno == EIO);
    CHECK (c_forward_list_size (list) == 3);
    CHECK (gsDestroyCount == destroyBefore + 1);

    gsCopyFailAt = SIZE_MAX;
    c_forward_list_free (list);
    return 0;
}

int main (void)
{
    CForwardList*     list = c_forward_list_new (destroy_int);
    CForwardList*     other = c_forward_list_new (destroy_int);
    CForwardListNode* first;
    CForwardListNode* second;
    void*             stolen;
    int               sum = 0;
    int               key = 3;

    CHECK (list != NULL && other != NULL);
    CHECK (c_forward_list_is_empty (list));
    CHECK (c_forward_list_front (list) == NULL);
    CHECK (c_forward_list_push_back (list, new_int (2)) == 0);
    CHECK (c_forward_list_push_front (list, new_int (1)) == 0);
    first = c_forward_list_front_node (list);
    second = c_forward_list_node_next (first);
    CHECK (*(int*)c_forward_list_node_data (first) == 1);
    CHECK (*(int*)c_forward_list_node_data (second) == 2);
    CHECK (c_forward_list_insert_after (list, second, new_int (3)) == 0);
    CHECK (c_forward_list_size (list) == 3);

    CHECK (c_forward_list_find_with (list, &key, equal_int) != NULL);
    CHECK (c_forward_list_find (list, c_forward_list_node_data (second)) == second);
    c_forward_list_reverse (list);
    CHECK (*(int*)c_forward_list_front (list) == 3);

    errno = 0;
    CHECK (c_forward_list_remove_node (other, first) == -1);
    CHECK (errno == EINVAL);
    CHECK (c_forward_list_size (list) == 3);

    stolen = c_forward_list_steal_node (list, first);
    CHECK (*(int*)stolen == 1);
    free (stolen);
    CHECK (gsDestroyCount == 0);
    CHECK (c_forward_list_remove (list, c_forward_list_front (list)));
    CHECK (gsDestroyCount == 1);
    stolen = c_forward_list_pop_front (list);
    CHECK (*(int*)stolen == 2);
    free (stolen);
    CHECK (c_forward_list_is_empty (list));

    CHECK (c_forward_list_push_back (list, new_int (4)) == 0);
    CHECK (c_forward_list_push_back (list, new_int (5)) == 0);
    gsVisitCount = 0;
    c_forward_list_visit (list, visit_int, &sum);
    CHECK (sum == 9 && gsVisitCount == 2);
    c_forward_list_clear (list);
    CHECK (gsDestroyCount == 3);

    c_forward_list_free (list);
    c_forward_list_free (other);
    CHECK (test_copy_rollback () == 0);
    CHECK (test_random_model () == 0);
    return 0;
}
