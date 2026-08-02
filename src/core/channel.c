#include "channel.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdio.h>

struct _CChannel
{
    FILE* stream;
    bool  writable;
};

CChannel* c_channel_open (const char* path, CChannelMode mode)
{
    const char* flags;
    CChannel*   channel;

    if (path == NULL) {
        errno = EINVAL;
        return NULL;
    }
    switch (mode) {
    case C_CHANNEL_READ:
        flags = "rb";
        break;
    case C_CHANNEL_WRITE:
        flags = "wb";
        break;
    case C_CHANNEL_APPEND:
        flags = "ab";
        break;
    default:
        errno = EINVAL;
        return NULL;
    }
    channel = (CChannel*)c_malloc (sizeof (*channel));
    if (channel == NULL) {
        return NULL;
    }
    channel->stream = fopen (path, flags);
    if (channel->stream == NULL) {
        c_free (channel);
        return NULL;
    }
    channel->writable = mode != C_CHANNEL_READ;
    return channel;
}

int c_channel_read (CChannel* channel, void* data, size_t size, size_t* transferred)
{
    size_t result;

    if (channel == NULL || channel->stream == NULL || (data == NULL && size != 0) || transferred == NULL ||
        channel->writable) {
        errno = EINVAL;
        return -1;
    }
    result = fread (data, 1, size, channel->stream);
    *transferred = result;
    if (ferror (channel->stream) != 0) {
        errno = EIO;
        return -1;
    }
    return 0;
}

int c_channel_write (CChannel* channel, const void* data, size_t size, size_t* transferred)
{
    size_t result;

    if (channel == NULL || channel->stream == NULL || (data == NULL && size != 0) || transferred == NULL ||
        !channel->writable) {
        errno = EINVAL;
        return -1;
    }
    result = fwrite (data, 1, size, channel->stream);
    *transferred = result;
    if (result != size && ferror (channel->stream) != 0) {
        errno = EIO;
        return -1;
    }
    return 0;
}

bool c_channel_close (CChannel* channel)
{
    bool result;

    if (channel == NULL) {
        return true;
    }
    result = fclose (channel->stream) == 0;
    if (!result) {
        errno = EIO;
    }
    c_free (channel);
    return result;
}
