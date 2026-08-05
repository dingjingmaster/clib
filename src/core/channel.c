#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX fdopen declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "channel.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

struct _CChannel
{
    FILE* stream;
    bool  readable;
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
    case C_CHANNEL_READ_WRITE:
        flags = "r+b";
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
    channel->readable = mode == C_CHANNEL_READ || mode == C_CHANNEL_READ_WRITE;
    channel->writable = mode != C_CHANNEL_READ;
    return channel;
}

CChannel* c_channel_open_fd (int descriptor, CChannelMode mode)
{
    const char* flags;
    CChannel*   channel;
    int         duplicate;
    FILE*       stream;

    if (descriptor < 0) {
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
    case C_CHANNEL_READ_WRITE:
        flags = "r+b";
        break;
    default:
        errno = EINVAL;
        return NULL;
    }
#if defined(_WIN32)
    duplicate = _dup (descriptor);
#else
    duplicate = dup (descriptor);
#endif
    if (duplicate < 0)
        return NULL;
#if defined(_WIN32)
    stream = _fdopen (duplicate, flags);
#else
    stream = fdopen (duplicate, flags);
#endif
    if (stream == NULL) {
#if defined(_WIN32)
        _close (duplicate);
#else
        close (duplicate);
#endif
        return NULL;
    }
    channel = (CChannel*)c_malloc (sizeof (*channel));
    if (channel == NULL) {
        fclose (stream);
        return NULL;
    }
    channel->stream = stream;
    channel->readable = mode == C_CHANNEL_READ || mode == C_CHANNEL_READ_WRITE;
    channel->writable = mode != C_CHANNEL_READ;
    return channel;
}

int c_channel_read (CChannel* channel, void* data, size_t size, size_t* transferred)
{
    size_t result;

    if (channel == NULL || channel->stream == NULL || (data == NULL && size != 0) || transferred == NULL ||
        !channel->readable) {
        errno = EINVAL;
        return -1;
    }
    if (size == 0) {
        *transferred = 0;
        return 0;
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
    if (size == 0) {
        *transferred = 0;
        return 0;
    }
    result = fwrite (data, 1, size, channel->stream);
    *transferred = result;
    if (result != size && ferror (channel->stream) != 0) {
        errno = EIO;
        return -1;
    }
    return 0;
}

int c_channel_flush (CChannel* channel)
{
    if (channel == NULL || channel->stream == NULL || !channel->writable) {
        errno = EINVAL;
        return -1;
    }
    if (fflush (channel->stream) != 0) {
        errno = EIO;
        return -1;
    }
    return 0;
}

bool c_channel_eof (const CChannel* channel)
{
    return channel != NULL && channel->stream != NULL && feof (channel->stream) != 0;
}

int c_channel_seek (CChannel* channel, long offset, int origin)
{
    if (channel == NULL || channel->stream == NULL ||
        (origin != SEEK_SET && origin != SEEK_CUR && origin != SEEK_END)) {
        errno = EINVAL;
        return -1;
    }
    if (fseek (channel->stream, offset, origin) != 0) {
        errno = EIO;
        return -1;
    }
    clearerr (channel->stream);
    return 0;
}

int c_channel_tell (const CChannel* channel, long* offset)
{
    long position;

    if (channel == NULL || channel->stream == NULL || offset == NULL) {
        errno = EINVAL;
        return -1;
    }
    position = ftell (channel->stream);
    if (position < 0) {
        errno = EIO;
        return -1;
    }
    *offset = position;
    return 0;
}

int c_channel_read_line (CChannel* channel, char** line, size_t* length)
{
    char*  result = NULL;
    size_t size = 0;
    size_t capacity = 0;
    int    character;

    if (channel == NULL || channel->stream == NULL || !channel->readable || line == NULL || length == NULL) {
        errno = EINVAL;
        return -1;
    }
    while ((character = fgetc (channel->stream)) != EOF) {
        if (size == SIZE_MAX) {
            c_free (result);
            errno = EOVERFLOW;
            return -1;
        }
        if (size + 1 >= capacity) {
            size_t newCapacity = capacity == 0 ? 64 : capacity * 2;
            char*  newResult;
            if (newCapacity <= capacity || newCapacity > SIZE_MAX - 1) {
                c_free (result);
                errno = EOVERFLOW;
                return -1;
            }
            newResult = (char*)c_realloc (result, newCapacity);
            if (newResult == NULL) {
                c_free (result);
                return -1;
            }
            result = newResult;
            capacity = newCapacity;
        }
        result[size++] = (char)character;
        if (character == '\n')
            break;
    }
    if (ferror (channel->stream) != 0) {
        c_free (result);
        errno = EIO;
        return -1;
    }
    if (size == 0) {
        c_free (result);
        errno = ENOENT;
        return -1;
    }
    result[size] = '\0';
    *line = result;
    *length = size;
    return 0;
}

int c_channel_read_line_utf8 (CChannel* channel, CCharsetEncoding encoding, char** line, size_t* length)
{
    char*  source = NULL;
    char*  result = NULL;
    size_t sourceLength;
    size_t required;

    if (line == NULL || length == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_channel_read_line (channel, &source, &sourceLength) != 0)
        return -1;
    if (c_charset_convert (c_string_view_from_data (source, sourceLength), encoding, C_CHARSET_UTF8, NULL, 0,
                           &required) != 0 &&
        errno != ERANGE) {
        c_free (source);
        return -1;
    }
    result = (char*)c_malloc (required + 1);
    if (result == NULL) {
        c_free (source);
        return -1;
    }
    if (c_charset_convert (c_string_view_from_data (source, sourceLength), encoding, C_CHARSET_UTF8, result, required,
                           &required) != 0) {
        c_free (source);
        c_free (result);
        return -1;
    }
    result[required] = '\0';
    c_free (source);
    *line = result;
    *length = required;
    return 0;
}

int c_channel_write_utf8 (CChannel* channel, CCharsetEncoding encoding, CStringView text, size_t* transferred)
{
    char*  encoded = NULL;
    size_t required;
    int    result;

    if (transferred == NULL || (text.data == NULL && text.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (c_charset_convert (text, C_CHARSET_UTF8, encoding, NULL, 0, &required) != 0 && errno != ERANGE)
        return -1;
    encoded = required == 0 ? NULL : (char*)c_malloc (required);
    if (required != 0 && encoded == NULL)
        return -1;
    if (c_charset_convert (text, C_CHARSET_UTF8, encoding, encoded, required, &required) != 0) {
        c_free (encoded);
        return -1;
    }
    result = c_channel_write (channel, encoded, required, transferred);
    c_free (encoded);
    return result;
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
