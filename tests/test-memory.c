#include <clib/memory.h>

#include <stddef.h>
#include <stdlib.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

int main (void)
{
    unsigned char* data;
    unsigned char* grown;
    unsigned char* shrunk;
    size_t         index;
    void*          zero;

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

    return 0;
}
