#include <clib/bytes.h>
#include <clib/memory.h>
#include <clib/string.h>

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

static int check_value (const CString* string, const void* data, size_t size)
{
    return c_string_size (string) == size && c_string_data (string)[size] == '\0' &&
           (size == 0 || memcmp (c_string_data (string), data, size) == 0);
}

int main (void)
{
    const char  binary[] = {'a', '\0', 'b'};
    const char  invalidUtf8[] = {'x', (char)0xFF, 'y'};
    CString*    string;
    CString*    copy;
    CString*    other;
    CStringView view;
    CBytes*     bytes;
    char*       taken;
    char*       data;
    size_t      size;
    size_t      replacements;

    string = c_string_new ("hello");
    CHECK (string != NULL);
    CHECK (check_value (string, "hello", 5));
    CHECK (c_string_capacity (string) >= 5);

    CHECK (c_string_append (string, " world") == 0);
    CHECK (c_string_prepend (string, "say: ") == 0);
    CHECK (c_string_insert (string, 5, "[") == 0);
    CHECK (c_string_insert_char (string, 6, ']') == 0);
    CHECK (check_value (string, "say: []hello world", 18));
    CHECK (c_string_erase (string, 5, 2) == 0);
    CHECK (c_string_overwrite (string, 5, "HELLO") == 0);
    CHECK (check_value (string, "say: HELLO world", 16));

    view = c_string_view (string);
    CHECK (c_string_append_length (string, view.data + 5, 5) == 0);
    CHECK (check_value (string, "say: HELLO worldHELLO", 21));
    CHECK (c_string_assign_length (string, binary, sizeof (binary)) == 0);
    CHECK (check_value (string, binary, sizeof (binary)));
    CHECK (c_string_assign_length (string, invalidUtf8, sizeof (invalidUtf8)) == 0);
    CHECK (check_value (string, invalidUtf8, sizeof (invalidUtf8)));
    CHECK (c_string_append_length (string, binary, sizeof (binary)) == 0);
    CHECK (c_string_size (string) == 6);
    CHECK (memcmp (c_string_data (string), "x\xFFya\0b", 6) == 0);
    CHECK (c_string_assign_length (string, binary, sizeof (binary)) == 0);
    CHECK (c_string_append_char (string, '\0') == 0);
    CHECK (c_string_size (string) == 4);

    CHECK (c_string_resize (string, 6) == 0);
    CHECK (c_string_data (string)[4] == '\0');
    CHECK (c_string_data (string)[5] == '\0');
    CHECK (c_string_resize (string, 3) == 0);
    CHECK (check_value (string, binary, sizeof (binary)));

    CHECK (c_string_assign (string, "one two one") == 0);
    CHECK (c_string_replace (string, c_string_view_from_cstr ("one"), c_string_view_from_cstr ("1"), 0,
                             &replacements) == 0);
    CHECK (replacements == 2);
    CHECK (check_value (string, "1 two 1", 7));
    CHECK (c_string_replace (string, c_string_view_from_cstr (""), c_string_view_from_cstr ("-"), 2, &replacements) ==
           0);
    CHECK (replacements == 2);
    CHECK (check_value (string, "-1- two 1", 9));
    CHECK (c_string_assign (string, "1 two 1") == 0);

    view = c_string_view (string);
    CHECK (c_string_overwrite_length (string, 0, view.data + 2, 3) == 0);
    CHECK (check_value (string, "twowo 1", 7));
    view = c_string_view (string);
    CHECK (c_string_assign_length (string, view.data + 3, 4) == 0);
    CHECK (check_value (string, "wo 1", 4));
    CHECK (c_string_assign (string, "1 two 1") == 0);

    CHECK (c_string_ascii_upper (string) == 0);
    CHECK (check_value (string, "1 TWO 1", 7));
    CHECK (c_string_ascii_lower (string) == 0);
    CHECK (check_value (string, "1 two 1", 7));

    copy = c_string_copy (string);
    CHECK (copy != NULL);
    CHECK (c_string_equal (string, copy));
    CHECK (c_string_compare (string, copy) == 0);
    CHECK (c_string_hash (string) == c_string_hash (copy));
    c_string_free (copy);

    errno = 0;
    CHECK (c_string_insert (string, 99, "x") == -1);
    CHECK (errno == ERANGE);
    CHECK (check_value (string, "1 two 1", 7));
    errno = 0;
    CHECK (c_string_reserve (string, SIZE_MAX) == -1);
    CHECK (errno == EOVERFLOW);
    CHECK (check_value (string, "1 two 1", 7));

    CHECK (c_string_free_to_data (string, &data, &size) == 0);
    CHECK (size == 7);
    CHECK (strcmp (data, "1 two 1") == 0);
    free (data);

    taken = (char*)malloc (6);
    CHECK (taken != NULL);
    memcpy (taken, "taken", 6);
    string = c_string_new_take (taken, 5);
    CHECK (string != NULL);
    CHECK (c_string_data (string) == taken);
    bytes = c_string_free_to_bytes (string);
    CHECK (bytes != NULL);
    CHECK (c_bytes_size (bytes) == 5);
    CHECK (memcmp (c_bytes_data (bytes), "taken", 5) == 0);
    c_bytes_unref (bytes);

    taken = (char*)malloc (2);
    CHECK (taken != NULL);
    taken[0] = 'x';
    taken[1] = 'y';
    errno = 0;
    CHECK (c_string_new_take (taken, 1) == NULL);
    CHECK (errno == EINVAL);
    free (taken);

    other = c_string_new_length (binary, sizeof (binary));
    CHECK (other != NULL);
    CHECK (check_value (other, binary, sizeof (binary)));
    c_string_clear (other);
    CHECK (check_value (other, "", 0));
    c_string_free (other);

    return 0;
}
