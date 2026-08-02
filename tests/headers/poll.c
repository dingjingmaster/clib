#include <clib/poll.h>

int main (void)
{
    CPollFd fd = {(intptr_t)-1, C_POLL_IN, 0};
    (void)fd;
    return 0;
}
