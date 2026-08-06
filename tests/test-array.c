#include <clib/array.h>
#include <clib/memory.h>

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

typedef struct Resource
{
    int* value;
} Resource;

static size_t gsDestroyCount;
static size_t gsCopyCount;
static size_t gsCopyFailAt = SIZE_MAX;

static int compare_ints (const void* left, const void* right)
{
    int leftValue = *(const int*)left;
    int rightValue = *(const int*)right;

    return (leftValue > rightValue) - (leftValue < rightValue);
}

static void destroy_resource (void* element)
{
    Resource* resource = (Resource*)element;

    free (resource->value);
    resource->value = NULL;
    ++gsDestroyCount;
}

static int copy_resource (const void* source, void* destination, void* userData)
{
    const Resource* sourceResource = (const Resource*)source;
    Resource*       destinationResource = (Resource*)destination;

    (void)userData;
    if (gsCopyCount++ == gsCopyFailAt) {
        errno = EIO;
        return -1;
    }
    destinationResource->value = (int*)malloc (sizeof (*destinationResource->value));
    if (destinationResource->value == NULL) {
        errno = ENOMEM;
        return -1;
    }
    *destinationResource->value = *sourceResource->value;
    return 0;
}

static int test_random_model (void)
{
    CArray*  array = c_array_new (sizeof (uint32_t), NULL);
    uint32_t model[256];
    size_t   modelSize = 0;
    uint32_t state = 0x12345678u;
    size_t   iteration;

    CHECK (array != NULL);
    for (iteration = 0; iteration < 2000; ++iteration) {
        uint32_t value;
        size_t   index;

        state = state * 1664525u + 1013904223u;
        value = state;
        if (modelSize == 0 || ((state & 3u) == 0 && modelSize < 256)) {
            CHECK (c_array_append (array, &value, 1) == 0);
            model[modelSize++] = value;
        } else if ((state & 3u) == 1 && modelSize < 256) {
            index = state % (modelSize + 1);
            CHECK (c_array_insert (array, index, &value, 1) == 0);
            if (index != modelSize) {
                memmove (&model[index + 1], &model[index], (modelSize - index) * sizeof (model[0]));
            }
            model[index] = value;
            ++modelSize;
        } else if ((state & 3u) == 2) {
            index = state % modelSize;
            CHECK (c_array_remove (array, index) == 0);
            if (index + 1 != modelSize) {
                memmove (&model[index], &model[index + 1], (modelSize - index - 1) * sizeof (model[0]));
            }
            --modelSize;
        } else {
            index = state % modelSize;
            CHECK (c_array_remove_fast (array, index) == 0);
            model[index] = model[modelSize - 1];
            --modelSize;
        }
        CHECK (c_array_size (array) == modelSize);
        CHECK (modelSize == 0 || memcmp (c_array_data (array), model, modelSize * sizeof (model[0])) == 0);
    }
    c_array_free (array);
    return 0;
}

int main (void)
{
    const int values[] = {1, 2, 3, 4};
    CArray*   array = c_array_new (sizeof (int), NULL);
    CArray*   copy;
    int*      data;
    size_t    count;
    size_t    foundIndex;
    Resource  resources[3];
    size_t    index;

    CHECK (array != NULL);
    CHECK (c_array_append (array, values, 4) == 0);
    CHECK (c_array_prepend (array, &(int){0}, 1) == 0);
    CHECK (c_array_insert (array, 2, c_array_data (array), 2) == 0);
    CHECK (c_array_size (array) == 7);
    CHECK (*(const int*)c_array_get (array, 0) == 0);
    CHECK (*(const int*)c_array_get (array, 2) == 0);
    CHECK (*(const int*)c_array_get (array, 3) == 1);

    CHECK (c_array_remove (array, 2) == 0);
    CHECK (c_array_remove_fast (array, 1) == 0);
    CHECK (c_array_remove_range (array, 1, 2) == 0);
    CHECK (c_array_size (array) == 3);
    CHECK (c_array_resize (array, 6) == 0);
    CHECK (*(const int*)c_array_get (array, 4) == 0);
    CHECK (c_array_resize (array, 2) == 0);
    c_array_clear (array);
    CHECK (c_array_append (array, (int[]){1, 3, 5, 7}, 4) == 0);
    CHECK (c_array_binary_search (array, &(int){5}, compare_ints, &foundIndex));
    CHECK (foundIndex == 2);
    CHECK (!c_array_binary_search (array, &(int){6}, compare_ints, &foundIndex));
    CHECK (foundIndex == 3);

    copy = c_array_copy (array, NULL, NULL, NULL);
    CHECK (copy != NULL);
    CHECK (memcmp (c_array_data (array), c_array_data (copy), 4 * sizeof (int)) == 0);
    c_array_free (copy);

    errno = 0;
    CHECK (c_array_reserve (array, SIZE_MAX) == -1);
    CHECK (errno == EOVERFLOW);
    CHECK (c_array_size (array) == 4);
    CHECK (c_array_to_data (array, (void**)&data, &count) == 0);
    CHECK (count == 4);
    free (data);

    gsDestroyCount = 0;
    for (index = 0; index < 3; ++index) {
        resources[index].value = (int*)malloc (sizeof (int));
        CHECK (resources[index].value != NULL);
        *resources[index].value = (int)index + 10;
    }
    array = c_array_new (sizeof (Resource), destroy_resource);
    CHECK (array != NULL);
    CHECK (c_array_append (array, resources, 3) == 0);
    gsCopyCount = 0;
    gsCopyFailAt = 1;
    errno = 0;
    copy = c_array_copy (array, copy_resource, NULL, destroy_resource);
    CHECK (copy == NULL);
    CHECK (errno == EIO);
    CHECK (gsDestroyCount == 1);
    CHECK (c_array_size (array) == 3);
    gsCopyCount = 0;
    gsCopyFailAt = SIZE_MAX;
    copy = c_array_copy (array, copy_resource, NULL, destroy_resource);
    CHECK (copy != NULL);
    CHECK (((const Resource*)c_array_get (copy, 1))->value != resources[1].value);
    CHECK (*((const Resource*)c_array_get (copy, 1))->value == 11);
    CHECK (c_array_remove_fast (array, 0) == 0);
    CHECK (gsDestroyCount == 2);
    c_array_clear (array);
    CHECK (gsDestroyCount == 4);
    c_array_free (array);
    c_array_free (copy);
    CHECK (gsDestroyCount == 7);
    array = c_array_new_full (true, sizeof (int), NULL);
    CHECK (array != NULL && c_array_is_zero_terminated (array));
    CHECK (c_array_append (array, (int[]){1, 2}, 2) == 0);
    CHECK (*(const int*)((const unsigned char*)c_array_data (array) + 2 * sizeof (int)) == 0);
    c_array_free (array);
    CHECK (test_random_model () == 0);
    return 0;
}
