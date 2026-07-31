#include <clib/memory.h>
#include <clib/string-view.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

int main (void)
{
    const char  embedded[] = {'a', '\0', 'b', 'c'};
    CStringView empty = c_string_view_from_cstr ("");
    CStringView value = c_string_view_from_data (embedded, sizeof (embedded));
    CStringView needle = c_string_view_from_data (embedded + 1, 2);
    CStringView part;
    char*       copy;

    CHECK (empty.data != NULL);
    CHECK (empty.size == 0);
    CHECK (value.size == sizeof (embedded));
    CHECK (c_string_view_find (value, needle, 0) == 1);
    CHECK (c_string_view_rfind (value, c_string_view_from_cstr ("c")) == 3);
    CHECK (c_string_view_find (value, empty, value.size) == value.size);
    CHECK (c_string_view_starts_with (value, c_string_view_from_cstr ("a")));
    CHECK (c_string_view_ends_with (value, c_string_view_from_cstr ("bc")));

    CHECK (c_string_view_subview (value, 1, 2, &part) == 0);
    CHECK (part.data == embedded + 1);
    CHECK (part.size == 2);
    CHECK (c_string_view_equal (part, needle));
    CHECK (c_string_view_compare (part, needle) == 0);

    part = c_string_view_trim_ascii (c_string_view_from_cstr (" \t\r\nvalue\v\f "));
    CHECK (part.size == 5);
    CHECK (memcmp (part.data, "value", 5) == 0);

    copy = c_string_view_to_cstr (value);
    CHECK (copy != NULL);
    CHECK (memcmp (copy, embedded, sizeof (embedded)) == 0);
    CHECK (copy[sizeof (embedded)] == '\0');
    c_free (copy);

    errno = 0;
    CHECK (c_string_view_subview (value, 4, 1, &part) == -1);
    CHECK (errno == ERANGE);
    errno = 0;
    CHECK (c_string_view_from_data (NULL, 1).data == NULL);
    CHECK (errno == EINVAL);
    CHECK (c_string_view_find (value, c_string_view_from_cstr ("x"), 0) == SIZE_MAX);

    return 0;
}
