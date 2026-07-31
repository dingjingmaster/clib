#include <clib/clib.h>

#include <stdio.h>

int main (void)
{
    static const char text[] = {'c', 'l', 'i', 'b', '\0', 'x'};
    CRefString*       first = c_ref_string_intern (text, sizeof (text));
    CRefString*       second = NULL;
    int               result = 0;

    if (first == NULL) {
        return 1;
    }
    second = c_ref_string_intern (text, sizeof (text));
    if (second == NULL) {
        c_ref_string_unref (first);
        return 1;
    }

    result = first == second && c_ref_string_length (first) == sizeof (text) ? 0 : 1;
    printf ("interned bytes: %zu\n", c_ref_string_length (first));
    c_ref_string_unref (first);
    c_ref_string_unref (second);
    return result;
}
