#include <clib/time.h>

#include <errno.h>
#include <stdint.h>

int main (void)
{
    int64_t first;
    int64_t second;

    errno = 0;
    if (c_time_monotonic_us (NULL) != -1 || errno != EINVAL) {
        return 1;
    }
    errno = 0;
    if (c_time_real_us (NULL) != -1 || errno != EINVAL) {
        return 2;
    }
    if (c_time_monotonic_us (&first) != 0 || c_time_monotonic_us (&second) != 0 || second < first) {
        return 3;
    }
    if (c_time_real_us (&first) != 0 || first <= 0) {
        return 4;
    }
    return 0;
}
