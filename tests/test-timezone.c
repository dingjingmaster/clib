#include <clib/timezone.h>

#include <errno.h>
#include <stdint.h>

int main (void)
{
    int32_t offset;

    errno = 0;
    if (c_timezone_current_offset (NULL) != -1 || errno != EINVAL) {
        return 1;
    }
    if (c_timezone_current_offset (&offset) != 0 || offset < -86400 || offset > 86400) {
        return 2;
    }
    return 0;
}
