#include <clib/pointer-array.h>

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
static size_t gsVisitCount;
static size_t gsCopyCount;
static size_t gsCopyFailAt = SIZE_MAX;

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
    copy = (int*)malloc (sizeof (*copy));
    if (copy == NULL) {
        errno = ENOMEM;
        return -1;
    }
    *copy = *(const int*)source;
    *result = copy;
    return 0;
}

static int compare_int_values (const void* left, const void* right)
{
    int leftValue = *(const int*)left;
    int rightValue = *(const int*)right;

    return (leftValue > rightValue) - (leftValue < rightValue);
}

static void visit_value (void* value, void* userData)
{
    (void)value;
    (void)userData;
    ++gsVisitCount;
}

static int* new_int (int value)
{
    int* result = (int*)malloc (sizeof (*result));

    if (result != NULL) {
        *result = value;
    }
    return result;
}

static int test_copy_rollback (void)
{
    CPointerArray* destination = c_pointer_array_new (destroy_int);
    CPointerArray* source = c_pointer_array_new (destroy_int);
    size_t         destroyBefore;

    CHECK (destination != NULL);
    CHECK (source != NULL);
    CHECK (c_pointer_array_append (destination, new_int (7)) == 0);
    CHECK (c_pointer_array_append (source, new_int (8)) == 0);
    CHECK (c_pointer_array_append (source, new_int (9)) == 0);
    CHECK (c_pointer_array_append (source, new_int (10)) == 0);

    destroyBefore = gsDestroyCount;
    gsCopyCount = 0;
    gsCopyFailAt = 1;
    errno = 0;
    CHECK (c_pointer_array_extend (destination, source, copy_int, NULL) == -1);
    CHECK (errno == EIO);
    CHECK (c_pointer_array_size (destination) == 1);
    CHECK (*(int*)c_pointer_array_get (destination, 0) == 7);
    CHECK (c_pointer_array_size (source) == 3);
    CHECK (*(int*)c_pointer_array_get (source, 2) == 10);
    CHECK (gsDestroyCount == destroyBefore + 1);

    gsCopyFailAt = SIZE_MAX;
    c_pointer_array_free (destination);
    c_pointer_array_free (source);
    return 0;
}

static int test_random_model (void)
{
    CPointerArray* array = c_pointer_array_new (NULL);
    int            values[256];
    void*          model[256];
    size_t         modelSize = 0;
    uint32_t       state = 0x89abcdefu;
    size_t         iteration;

    CHECK (array != NULL);
    for (iteration = 0; iteration < 2000; ++iteration) {
        size_t index;
        void*  value;

        state = state * 1664525u + 1013904223u;
        value = (state & 7u) == 0 ? NULL : (void*)&values[(state >> 8u) % 256u];
        if (modelSize == 0 || ((state & 3u) == 0 && modelSize < 256)) {
            CHECK (c_pointer_array_append (array, value) == 0);
            model[modelSize++] = value;
        } else if ((state & 3u) == 1 && modelSize < 256) {
            index = state % (modelSize + 1);
            CHECK (c_pointer_array_insert (array, index, value) == 0);
            if (index != modelSize) {
                memmove (&model[index + 1], &model[index], (modelSize - index) * sizeof (model[0]));
            }
            model[index] = value;
            ++modelSize;
        } else if ((state & 3u) == 2) {
            index = state % modelSize;
            CHECK (c_pointer_array_steal (array, index) == model[index]);
            if (index + 1 != modelSize) {
                memmove (&model[index], &model[index + 1], (modelSize - index - 1) * sizeof (model[0]));
            }
            --modelSize;
        } else {
            index = state % modelSize;
            CHECK (c_pointer_array_steal_fast (array, index) == model[index]);
            model[index] = model[modelSize - 1];
            --modelSize;
        }
        CHECK (c_pointer_array_size (array) == modelSize);
        CHECK (c_pointer_array_data (array)[modelSize] == NULL);
        CHECK (modelSize == 0 || memcmp (c_pointer_array_data (array), model, modelSize * sizeof (model[0])) == 0);
    }
    c_pointer_array_free (array);
    return 0;
}

static int test_take_and_overflow (void)
{
    CPointerArray* array;
    void**         data = (void**)malloc (2 * sizeof (*data));
    size_t         size;

    CHECK (data != NULL);
    data[0] = new_int (21);
    data[1] = new_int (22);
    CHECK (data[0] != NULL && data[1] != NULL);

    array = c_pointer_array_new_take (data, 2, NULL);
    CHECK (array != NULL);
    CHECK (c_pointer_array_data (array)[2] == NULL);
    errno = 0;
    CHECK (c_pointer_array_reserve (array, SIZE_MAX) == -1);
    CHECK (errno == EOVERFLOW);
    CHECK (c_pointer_array_size (array) == 2);
    CHECK (*(int*)c_pointer_array_get (array, 0) == 21);

    CHECK (c_pointer_array_to_data (array, &data, &size) == 0);
    CHECK (size == 2 && data[2] == NULL);
    free (data[0]);
    free (data[1]);
    free (data);
    return 0;
}

int main (void)
{
    CPointerArray* array = c_pointer_array_new (destroy_int);
    CPointerArray* copy;
    CPointerArray* source;
    void*          stolen;
    void**         data;
    size_t         size;
    size_t         index;

    gsCopyFailAt = SIZE_MAX;
    CHECK (array != NULL);
    CHECK (c_pointer_array_data (array)[0] == NULL);
    CHECK (c_pointer_array_append (array, new_int (1)) == 0);
    CHECK (c_pointer_array_append (array, NULL) == 0);
    CHECK (c_pointer_array_insert (array, 1, new_int (2)) == 0);
    CHECK (c_pointer_array_size (array) == 3);
    CHECK (c_pointer_array_data (array)[3] == NULL);
    CHECK (*(int*)c_pointer_array_get (array, 1) == 2);
    CHECK (c_pointer_array_find (array, c_pointer_array_get (array, 1), &index));
    CHECK (index == 1);

    stolen = c_pointer_array_steal (array, 1);
    CHECK (*(int*)stolen == 2);
    free (stolen);
    CHECK (gsDestroyCount == 0);
    CHECK (c_pointer_array_remove (array, 0) == 0);
    CHECK (gsDestroyCount == 1);

    CHECK (c_pointer_array_resize (array, 3) == 0);
    CHECK (c_pointer_array_get (array, 0) == NULL);
    CHECK (c_pointer_array_get (array, 2) == NULL);
    CHECK (c_pointer_array_append (array, new_int (4)) == 0);

    CHECK (c_pointer_array_remove_range (array, 0, 3) == 0);
    CHECK (c_pointer_array_size (array) == 1);
    copy = c_pointer_array_copy (array, copy_int, NULL, destroy_int);
    CHECK (copy != NULL);
    CHECK (*(int*)c_pointer_array_get (copy, 0) == 4);

    source = c_pointer_array_new (destroy_int);
    CHECK (source != NULL);
    CHECK (c_pointer_array_append (source, new_int (5)) == 0);
    CHECK (c_pointer_array_extend (copy, source, copy_int, NULL) == 0);
    CHECK (*(int*)c_pointer_array_get (copy, 1) == 5);
    CHECK (c_pointer_array_extend_take (copy, source) == 0);
    CHECK (*(int*)c_pointer_array_get (copy, 2) == 5);
    CHECK (c_pointer_array_sort_values (copy, compare_int_values) == 0);
    CHECK (*(int*)c_pointer_array_get (copy, 0) == 4);
    CHECK (*(int*)c_pointer_array_get (copy, 1) == 5);
    CHECK (*(int*)c_pointer_array_get (copy, 2) == 5);

    gsVisitCount = 0;
    c_pointer_array_visit (copy, visit_value, NULL);
    CHECK (gsVisitCount == 3);

    CHECK (c_pointer_array_to_data (array, &data, &size) == 0);
    CHECK (size == 1 && data[1] == NULL);
    destroy_int (data[0]);
    free (data);
    c_pointer_array_free (copy);
    CHECK (gsDestroyCount == 8);
    CHECK (test_copy_rollback () == 0);
    CHECK (test_random_model () == 0);
    CHECK (test_take_and_overflow () == 0);
    return 0;
}
