#include <clib/clib.h>

#include <stdio.h>

int main (void)
{
    CString*      message = c_string_new ("items");
    CStringArray* items = c_string_array_new ();
    char*         joined;

    if (message == NULL || items == NULL) {
        c_string_free (message);
        c_string_array_free (items);
        return 1;
    }
    if (c_string_array_append (items, "alpha") != 0 || c_string_array_append (items, "beta") != 0 ||
        c_string_array_append (items, "gamma") != 0) {
        c_string_free (message);
        c_string_array_free (items);
        return 1;
    }
    joined = c_string_array_join (items, ", ");
    if (joined == NULL ||
        c_string_append_printf (message, " (%llu): %s", (unsigned long long)c_string_array_size (items), joined) != 0) {
        c_free (joined);
        c_string_free (message);
        c_string_array_free (items);
        return 1;
    }
    puts (c_string_data (message));
    c_free (joined);
    c_string_free (message);
    c_string_array_free (items);
    return 0;
}
