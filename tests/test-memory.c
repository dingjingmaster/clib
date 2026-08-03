#include <clib/memory.h>
#include <clib/types.h>

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

static size_t gDestroyed = 0;

static void destroy_count (void* value)
{
    if (value != NULL) {
        ++gDestroyed;
        c_free (value);
    }
}

int main (void)
{
    unsigned char* data;
    unsigned char* grown;
    unsigned char* copy;
    unsigned char* shrunk;
    size_t         index;
    void*          zero;
    void*          stolen;

    data = (unsigned char*)c_malloc (4);
    CHECK (data != NULL);
    for (index = 0; index < 4; ++index) {
        data[index] = (unsigned char)(index + 1);
    }

    grown = (unsigned char*)c_realloc (data, 8);
    if (grown == NULL) {
        c_free (data);
        return __LINE__;
    }
    for (index = 0; index < 4; ++index) {
        CHECK (grown[index] == (unsigned char)(index + 1));
    }

    shrunk = (unsigned char*)c_realloc (grown, 2);
    if (shrunk == NULL) {
        c_free (grown);
        return __LINE__;
    }
    CHECK (shrunk[0] == 1);
    CHECK (shrunk[1] == 2);
    free (shrunk);

    data = (unsigned char*)c_calloc (8, sizeof (*data));
    CHECK (data != NULL);
    for (index = 0; index < 8; ++index) {
        CHECK (data[index] == 0);
    }
    free (data);

    zero = c_malloc0 (8);
    CHECK (zero != NULL);
    for (index = 0; index < 8; ++index) {
        CHECK (((unsigned char*)zero)[index] == 0);
    }
    c_free (zero);

    data = (unsigned char*)malloc (8);
    CHECK (data != NULL);
    c_free (data);

    c_free (NULL);

    zero = c_malloc (0);
    c_free (zero);
    zero = c_calloc (0, sizeof (unsigned char));
    c_free (zero);
    zero = c_realloc (NULL, 0);
    c_free (zero);

    data = (unsigned char*)c_malloc_array (4, sizeof (*data));
    CHECK (data != NULL);
    memset (data, 0x5a, 4);

    errno = 0;
    CHECK (c_realloc_array (data, SIZE_MAX, 2) == NULL);
    CHECK (errno == EOVERFLOW);
    for (index = 0; index < 4; ++index) {
        CHECK (data[index] == 0x5a);
    }
    c_free (data);

    data = (unsigned char*)c_calloc_array (8, sizeof (*data));
    CHECK (data != NULL);
    for (index = 0; index < 8; ++index) {
        CHECK (data[index] == 0);
    }

    copy = (unsigned char*)c_memdup (data, 8);
    CHECK (copy != NULL);
    CHECK (memcmp (copy, data, 8) == 0);
    c_free (copy);
    c_free (data);

    errno = 0;
    CHECK (c_malloc_array (SIZE_MAX, 2) == NULL);
    CHECK (errno == EOVERFLOW);
    errno = 0;
    CHECK (c_calloc_array (SIZE_MAX, 2) == NULL);
    CHECK (errno == EOVERFLOW);
    errno = 0;
    CHECK (c_memdup (NULL, 1) == NULL);
    CHECK (errno == EINVAL);

    zero = c_memdup (NULL, 0);
    c_free (zero);

    data = (unsigned char*)c_malloc (8);
    CHECK (data != NULL);
    memset (data, 0x5a, 8);
    CHECK (c_memzero (data, 8) == 0);
    for (index = 0; index < 8; ++index) {
        CHECK (data[index] == 0);
    }
    c_free (data);

    CHECK (c_memzero (NULL, 0) == 0);
    errno = 0;
    CHECK (c_memzero (NULL, 1) == -1);
    CHECK (errno == EINVAL);

    zero = c_malloc (1);
    CHECK (zero != NULL);
    c_clear_pointer (&zero, destroy_count);
    CHECK (zero == NULL && gDestroyed == 1);
    c_clear_pointer (&zero, destroy_count);

    zero = c_malloc (1);
    CHECK (zero != NULL);
    stolen = c_steal_pointer (&zero);
    CHECK (stolen != NULL);
    CHECK (zero == NULL);
    c_free (stolen);

    zero = c_malloc (1);
    CHECK (zero != NULL);
    stolen = zero;
    c_nullify_pointer (&zero);
    CHECK (zero == NULL);
    c_free (stolen);

    return 0;
}
