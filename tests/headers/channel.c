#include <clib/channel.h>

#include <assert.h>
#include <stddef.h>

int main (void)
{
    CChannel*    channel = NULL;
    CStringView  terminator;
    unsigned int flags;
    size_t       terminatorPosition;

    (void)terminatorPosition;
    (void)terminator;
    (void)flags;
    assert (c_channel_get_flags (channel, &flags) == -1);
    assert (c_channel_get_line_terminator (channel, &terminator) == -1);
    assert (c_channel_read_line_full (channel, NULL, NULL, &terminatorPosition) == -1);
    return 0;
}
