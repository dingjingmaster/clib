#include <clib/string-chunk.h>

#include <errno.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

int main (void)
{
    const char    binary[] = {'a', '\0', 'b'};
    CStringChunk* chunk;
    const char*   first;
    const char*   second;
    const char*   large;

    chunk = c_string_chunk_new (4);
    CHECK (chunk != NULL);
    first = c_string_chunk_insert (chunk, "one");
    CHECK (first != NULL && strcmp (first, "one") == 0);
    second = c_string_chunk_insert_length (chunk, binary, sizeof (binary));
    CHECK (second != NULL && memcmp (second, binary, sizeof (binary)) == 0 && second[3] == '\0');
    CHECK (first[0] == 'o');
    large = c_string_chunk_insert (chunk, "large-value");
    CHECK (large != NULL && strcmp (large, "large-value") == 0);

    errno = 0;
    CHECK (c_string_chunk_insert (chunk, NULL) == NULL && errno == EINVAL);
    errno = 0;
    CHECK (c_string_chunk_insert_length (chunk, NULL, 1) == NULL && errno == EINVAL);
    CHECK (c_string_chunk_insert_length (chunk, NULL, 0) != NULL);
    c_string_chunk_free (chunk);

    chunk = c_string_chunk_new (0);
    CHECK (chunk != NULL);
    CHECK (c_string_chunk_insert (chunk, "default") != NULL);
    c_string_chunk_free (chunk);
    c_string_chunk_free (NULL);
    return 0;
}
