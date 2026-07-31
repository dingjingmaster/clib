#include <clib/queue.h>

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

static int test_random_model (void)
{
    CQueue*  queue = c_queue_new (NULL);
    int      values[2000];
    void*    model[256];
    size_t   modelSize = 0;
    uint32_t state = 0xabcdef01u;
    size_t   iteration;

    CHECK (queue != NULL);
    for (iteration = 0; iteration < 2000; ++iteration) {
        size_t action;
        size_t index;
        void*  value;

        state = state * 1664525u + 1013904223u;
        values[iteration] = (int)state;
        action = state % 7u;
        if (modelSize == 0 || (action == 0 && modelSize < 256)) {
            CHECK (c_queue_push_front (queue, &values[iteration]) == 0);
            memmove (&model[1], &model[0], modelSize * sizeof (model[0]));
            model[0] = &values[iteration];
            ++modelSize;
        } else if (action == 1 && modelSize < 256) {
            CHECK (c_queue_push_back (queue, &values[iteration]) == 0);
            model[modelSize++] = &values[iteration];
        } else if (action == 2 && modelSize < 256) {
            index = state % (modelSize + 1);
            CHECK (c_queue_push_at (queue, index, &values[iteration]) == 0);
            memmove (&model[index + 1], &model[index], (modelSize - index) * sizeof (model[0]));
            model[index] = &values[iteration];
            ++modelSize;
        } else if (action == 3) {
            CHECK (c_queue_pop_front (queue) == model[0]);
            --modelSize;
            memmove (&model[0], &model[1], modelSize * sizeof (model[0]));
        } else if (action == 4) {
            CHECK (c_queue_pop_back (queue) == model[modelSize - 1]);
            --modelSize;
        } else if (action == 5) {
            index = state % modelSize;
            CHECK (c_queue_pop_at (queue, index) == model[index]);
            --modelSize;
            memmove (&model[index], &model[index + 1], (modelSize - index) * sizeof (model[0]));
        } else {
            size_t left = 0;
            size_t right = modelSize - 1;
            c_queue_reverse (queue);
            while (left < right) {
                value = model[left];
                model[left++] = model[right];
                model[right--] = value;
            }
        }
        CHECK (c_queue_size (queue) == modelSize);
        for (index = 0; index < modelSize; ++index) {
            CHECK (c_queue_peek_at (queue, index) == model[index]);
        }
    }
    c_queue_free (queue);
    return 0;
}

int main (void)
{
    CQueue* queue = c_queue_new (destroy_int);
    CQueue* copy;
    void*   value;
    size_t  index;
    size_t  destroyBefore;
    int     key = 2;

    CHECK (queue != NULL);
    CHECK (c_queue_is_empty (queue));
    CHECK (c_queue_peek_front (queue) == NULL);
    CHECK (c_queue_pop_back (queue) == NULL);
    CHECK (c_queue_push_back (queue, NULL) == 0);
    CHECK (!c_queue_is_empty (queue));
    CHECK (c_queue_peek_front (queue) == NULL);
    CHECK (c_queue_pop_front (queue) == NULL);
    CHECK (c_queue_is_empty (queue));
    CHECK (c_queue_push_back (queue, new_int (2)) == 0);
    CHECK (c_queue_push_front (queue, new_int (1)) == 0);
    CHECK (c_queue_push_at (queue, 2, new_int (4)) == 0);
    CHECK (c_queue_push_at (queue, 2, new_int (3)) == 0);
    CHECK (c_queue_size (queue) == 4);
    CHECK (*(int*)c_queue_peek_front (queue) == 1);
    CHECK (*(int*)c_queue_peek_back (queue) == 4);
    CHECK (*(int*)c_queue_peek_at (queue, 2) == 3);
    CHECK (c_queue_find_with (queue, &key, equal_int, &index));
    CHECK (index == 1);

    value = c_queue_pop_at (queue, 1);
    CHECK (*(int*)value == 2);
    free (value);
    CHECK (gsDestroyCount == 0);
    CHECK (c_queue_drop_front (queue) == 0);
    CHECK (gsDestroyCount == 1);
    value = c_queue_pop_back (queue);
    CHECK (*(int*)value == 4);
    free (value);
    CHECK (c_queue_size (queue) == 1);

    c_queue_reverse (queue);
    CHECK (*(int*)c_queue_peek_front (queue) == 3);
    destroyBefore = gsDestroyCount;
    gsCopyCount = 0;
    gsCopyFailAt = 0;
    errno = 0;
    copy = c_queue_copy (queue, copy_int, NULL, destroy_int);
    CHECK (copy == NULL);
    CHECK (errno == EIO);
    CHECK (gsDestroyCount == destroyBefore);
    gsCopyFailAt = SIZE_MAX;

    CHECK (c_queue_remove (queue, c_queue_peek_front (queue)));
    CHECK (gsDestroyCount == 2);
    CHECK (c_queue_is_empty (queue));
    c_queue_free (queue);
    CHECK (test_random_model () == 0);
    return 0;
}
