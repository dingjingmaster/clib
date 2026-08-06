#include <clib/byte-array.h>
#include <clib/bytes.h>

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

static int test_random_model (void)
{
    CByteArray*   array = c_byte_array_new ();
    unsigned char model[256];
    size_t        modelSize = 0;
    uint32_t      state = 0x2468ace1u;
    size_t        iteration;

    CHECK (array != NULL);
    for (iteration = 0; iteration < 2000; ++iteration) {
        unsigned char value;
        size_t        index;

        state = state * 1664525u + 1013904223u;
        value = (unsigned char)state;
        if (modelSize == 0 || ((state & 3u) == 0 && modelSize < sizeof (model))) {
            CHECK (c_byte_array_append (array, &value, 1) == 0);
            model[modelSize++] = value;
        } else if ((state & 3u) == 1 && modelSize < sizeof (model)) {
            index = state % (modelSize + 1);
            CHECK (c_byte_array_insert (array, index, &value, 1) == 0);
            if (index != modelSize) {
                memmove (&model[index + 1], &model[index], modelSize - index);
            }
            model[index] = value;
            ++modelSize;
        } else if ((state & 3u) == 2) {
            index = state % modelSize;
            CHECK (c_byte_array_remove (array, index) == 0);
            if (index + 1 != modelSize) {
                memmove (&model[index], &model[index + 1], modelSize - index - 1);
            }
            --modelSize;
        } else {
            index = state % modelSize;
            CHECK (c_byte_array_remove_fast (array, index) == 0);
            model[index] = model[modelSize - 1];
            --modelSize;
        }
        CHECK (c_byte_array_size (array) == modelSize);
        CHECK (modelSize == 0 || memcmp (c_byte_array_data (array), model, modelSize) == 0);
    }
    c_byte_array_free (array);
    return 0;
}

int main (void)
{
    const unsigned char values[] = {1, 2, 3, 4};
    CByteArray*         array = c_byte_array_new ();
    CByteArray*         copy;
    CByteArray*         ref;
    CBytes*             bytes;
    unsigned char*      data;
    size_t              size;
    size_t              index;

    CHECK (array != NULL);
    CHECK (c_byte_array_append (array, values, sizeof (values)) == 0);
    CHECK (c_byte_array_prepend (array, (const unsigned char[]){0}, 1) == 0);
    CHECK (c_byte_array_insert (array, 2, c_byte_array_data (array), 2) == 0);
    CHECK (c_byte_array_size (array) == 7);
    CHECK (*c_byte_array_get (array, 0) == 0);
    CHECK (*c_byte_array_get (array, 2) == 0);
    CHECK (*c_byte_array_get (array, 3) == 1);

    CHECK (c_byte_array_remove (array, 2) == 0);
    CHECK (c_byte_array_remove_fast (array, 1) == 0);
    CHECK (c_byte_array_remove_range (array, 1, 2) == 0);
    CHECK (c_byte_array_resize (array, 6) == 0);
    CHECK (*c_byte_array_get (array, 4) == 0);

    copy = c_byte_array_copy (array);
    CHECK (copy != NULL);
    CHECK (c_byte_array_size (copy) == c_byte_array_size (array));
    CHECK (memcmp (c_byte_array_data (copy), c_byte_array_data (array), c_byte_array_size (array)) == 0);
    c_byte_array_free (copy);

    CHECK (c_byte_array_find (array, (const unsigned char[]){2, 3}, 2, &index));
    CHECK (index == 1);
    CHECK (!c_byte_array_find (array, (const unsigned char[]){3, 2}, 2, &index));
    CHECK (c_byte_array_extend (array, (const unsigned char[]){9, 10}, 2) == 0);
    CHECK (c_byte_array_size (array) == 8);
    CHECK (*c_byte_array_get (array, 6) == 9);
    CHECK (*c_byte_array_get (array, 7) == 10);

    ref = c_byte_array_ref (array);
    CHECK (ref == array);
    errno = 0;
    CHECK (c_byte_array_steal (array, &data, &size) == -1 && errno == EINVAL);
    c_byte_array_unref (ref);

    errno = 0;
    CHECK (c_byte_array_reserve (array, SIZE_MAX) == -1);
    CHECK (errno == EOVERFLOW);
    CHECK (c_byte_array_size (array) == 8);

    CHECK (c_byte_array_steal (array, &data, &size) == 0);
    CHECK (size == 8);
    free (data);

    data = (unsigned char*)malloc (sizeof (values));
    CHECK (data != NULL);
    memcpy (data, values, sizeof (values));
    array = c_byte_array_new_take (data, sizeof (values));
    CHECK (array != NULL);
    CHECK (c_byte_array_data (array) == data);
    bytes = c_byte_array_to_bytes (array);
    CHECK (bytes != NULL);
    CHECK (c_bytes_data (bytes) == data);
    CHECK (c_bytes_size (bytes) == sizeof (values));
    c_bytes_unref (bytes);

    CHECK (test_random_model () == 0);
    return 0;
}
