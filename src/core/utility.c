#include "utility.h"

#include <errno.h>
#include <stdlib.h>

int c_atexit (CVoidFunc function)
{
    if (function == NULL) {
        errno = EINVAL;
        return -1;
    }

    if (atexit (function) != 0) {
        errno = EIO;
        return -1;
    }

    return 0;
}
