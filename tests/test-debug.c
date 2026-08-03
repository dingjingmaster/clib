#include <clib/debug.h>

#include <assert.h>

int main (void)
{
    const CDebugKey keys[] = {{"key1", 1}, {"key2", 2}, {"key3", 4}};

    assert (c_parse_debug_string (NULL, keys, 3) == 0);
    assert (c_parse_debug_string ("key1:key2", keys, 3) == 3);
    assert (c_parse_debug_string ("KEY1;key2", keys, 3) == 3);
    assert (c_parse_debug_string ("all,key1", keys, 3) == 6);
    assert (c_parse_debug_string ("unknown", keys, 3) == 0);
    return 0;
}
