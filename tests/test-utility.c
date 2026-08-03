#include <clib/utility.h>

#include <errno.h>

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            return __LINE__;                                                                                           \
        }                                                                                                              \
    } while (0)

static void noop (void)
{
}

int main (void)
{
    errno = 0;
    CHECK (c_atexit (NULL) == -1);
    CHECK (errno == EINVAL);
    CHECK (c_atexit (noop) == 0);
    return 0;
}
