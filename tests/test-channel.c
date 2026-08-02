#include <clib/channel.h>

#include <errno.h>
#include <stdio.h>
#include <string.h>

int main (void)
{
    const char path[] = "clib-test-channel.bin";
    const char expected[] = "channel";
    char       buffer[sizeof (expected)] = {0};
    CChannel*  channel;
    size_t     transferred;

    channel = c_channel_open (path, C_CHANNEL_WRITE);
    if (channel == NULL) {
        remove (path);
        return 1;
    }
    if (c_channel_write (channel, expected, sizeof (expected) - 1, &transferred) != 0 ||
        transferred != sizeof (expected) - 1 || !c_channel_close (channel)) {
        remove (path);
        return 1;
    }
    channel = c_channel_open (path, C_CHANNEL_READ);
    if (channel == NULL) {
        remove (path);
        return 2;
    }
    if (c_channel_read (channel, buffer, sizeof (expected) - 1, &transferred) != 0 ||
        transferred != sizeof (expected) - 1 || memcmp (buffer, expected, transferred) != 0 ||
        !c_channel_close (channel)) {
        remove (path);
        return 2;
    }
    remove (path);
    errno = 0;
    if (c_channel_open (NULL, C_CHANNEL_READ) != NULL || errno != EINVAL) {
        return 3;
    }
    return 0;
}
