#include <clib/string-pool.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

int main (void)
{
    const char   binary[] = {'a', '\0', 'b'};
    CStringPool* pool = c_string_pool_new (16);
    const char*  first;
    const char*  second;
    const char*  value;
    char         text[32];
    size_t       index;

    CHECK (pool != NULL);
    first = c_string_pool_insert (pool, "first");
    second = c_string_pool_insert (pool, "first");
    CHECK (first != NULL && second != NULL);
    CHECK (first != second);

    first = c_string_pool_intern (pool, "shared");
    second = c_string_pool_intern (pool, "shared");
    CHECK (first != NULL && first == second);

    first = c_string_pool_intern_length (pool, binary, sizeof (binary));
    second = c_string_pool_intern_length (pool, binary, sizeof (binary));
    CHECK (first == second);
    CHECK (memcmp (first, binary, sizeof (binary)) == 0);
    CHECK (first[sizeof (binary)] == '\0');

    value = c_string_pool_insert_length (pool, "012345678901234567890123456789", 30);
    CHECK (value != NULL);
    CHECK (memcmp (value, "012345678901234567890123456789", 30) == 0);

    for (index = 0; index < 1000; ++index) {
        CHECK (snprintf (text, sizeof (text), "value-%lu", (unsigned long)index) > 0);
        CHECK (c_string_pool_intern (pool, text) != NULL);
    }
    CHECK (strcmp (first = c_string_pool_intern (pool, "value-777"), "value-777") == 0);
    CHECK (first == c_string_pool_intern (pool, "value-777"));

    c_string_pool_clear (pool);
    first = c_string_pool_intern (pool, "after-clear");
    CHECK (first != NULL);
    CHECK (first == c_string_pool_intern (pool, "after-clear"));

    errno = 0;
    CHECK (c_string_pool_insert_length (pool, NULL, 1) == NULL);
    CHECK (errno == EINVAL);
    c_string_pool_free (pool);
    return 0;
}
