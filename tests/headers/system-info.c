#include <clib/memory.h>
#include <clib/system-info.h>

int main (void)
{
    char* value;
    if (c_system_get_user_cache_dir (&value) != 0)
        return 1;
    c_free (value);
    return 0;
}
