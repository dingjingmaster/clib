#include <clib/channel.h>

#include <assert.h>
#include <stddef.h>

int main (void)
{
    CChannel*    channel = NULL;
    CStringView  terminator;
    unsigned int flags;
    size_t       bufferSize;
    size_t       terminatorPosition;
    bool         closeOnUnref;
    bool         buffered;

    (void)terminatorPosition;
    (void)terminator;
    (void)flags;
    (void)bufferSize;
    (void)closeOnUnref;
    (void)buffered;
    assert (c_channel_error_quark () != C_QUARK_INVALID);
    assert (c_channel_error_from_errno (0) == C_CHANNEL_ERROR_FAILED);
    assert (c_channel_ref (channel) == NULL);
    c_channel_unref (channel);
    assert (c_channel_set_close_on_unref (channel, true) == -1);
    assert (c_channel_get_close_on_unref (channel, &closeOnUnref) == -1);
    assert (c_channel_get_flags (channel, &flags) == -1);
    assert (c_channel_set_buffered (channel, true) == -1);
    assert (c_channel_get_buffered (channel, &buffered) == -1);
    assert (c_channel_set_buffer_size (channel, 64) == -1);
    assert (c_channel_get_buffer_size (channel, &bufferSize) == -1);
    assert (c_channel_get_line_terminator (channel, &terminator) == -1);
    assert (c_channel_read_line_full (channel, NULL, NULL, &terminatorPosition) == -1);
    return 0;
}
