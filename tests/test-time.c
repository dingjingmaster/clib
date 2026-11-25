#include <clib/time.h>

#include <errno.h>
#include <stdint.h>
#include <time.h>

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

    // Test c_localtime_r
    errno = 0;
    struct tm result;
    time_t now = time(NULL);
    if (c_localtime_r(&now, NULL) != NULL || errno != EINVAL) {
        return 5;
    }
    if (c_localtime_r(&now, &result) == NULL) {
        return 6;
    }

    // Verify that result is populated (very basic check, not necessarily correct but non-zero)
    if (result.tm_year == 0 && result.tm_mon == 0 && result.tm_mday == 0) {
        return 7;
    }

    return 0;
}
