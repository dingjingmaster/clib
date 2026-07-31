#include <clib/memory.h>
#include <clib/string-array.h>
#include <clib/string-util.h>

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

int main (void)
{
    const char*   more[] = {"three", ""};
    CStringArray* array = c_string_array_new ();
    CStringArray* copy;
    char*         taken;
    char*         joined;
    char**        values;
    size_t        count;

    CHECK (array != NULL);
    CHECK (c_string_array_size (array) == 0);
    CHECK (c_string_array_append (array, "one") == 0);

    taken = (char*)malloc (4);
    CHECK (taken != NULL);
    memcpy (taken, "two", 4);
    CHECK (c_string_array_append_take (array, taken) == 0);
    CHECK (c_string_array_append_many (array, more, 2) == 0);
    CHECK (c_string_array_size (array) == 4);
    CHECK (strcmp (c_string_array_get (array, 1), "two") == 0);
    errno = 0;
    CHECK (c_string_array_reserve (array, SIZE_MAX) == -1);
    CHECK (errno == EOVERFLOW);
    CHECK (c_string_array_size (array) == 4);
    errno = 0;
    CHECK (c_string_array_append_many (array, (const char* const[]){"ok", NULL}, 2) == -1);
    CHECK (errno == EINVAL);
    CHECK (c_string_array_size (array) == 4);

    joined = c_string_array_join (array, ":");
    CHECK (joined != NULL);
    CHECK (strcmp (joined, "one:two:three:") == 0);
    c_free (joined);

    copy = c_string_array_copy (array);
    CHECK (copy != NULL);
    c_string_array_clear (copy);
    CHECK (c_string_array_size (copy) == 0);
    c_string_array_free (copy);

    errno = 0;
    CHECK (c_string_array_get (array, 4) == NULL);
    CHECK (errno == ERANGE);
    CHECK (c_string_array_to_strv (array, &values, &count) == 0);
    CHECK (count == 4);
    CHECK (values[4] == NULL);
    CHECK (strcmp (values[2], "three") == 0);
    c_strv_free (values, count);

    array = c_string_array_new ();
    CHECK (array != NULL);
    CHECK (c_string_array_to_strv (array, &values, &count) == 0);
    CHECK (count == 0);
    CHECK (values[0] == NULL);
    c_strv_free (values, count);

    return 0;
}
