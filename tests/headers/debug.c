#include <clib/debug.h>

int main (void)
{
    return c_parse_debug_string (NULL, NULL, 0) == 0 ? 0 : 1;
}
