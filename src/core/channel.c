#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX fdopen declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "channel.h"

#include "ref-count.h"
#include "source.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#include <sys/stat.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

struct _CChannel
{
    CRefCount          refCount;
    FILE*              stream;
    bool               readable;
    bool               writable;
    bool               append;
    bool               closeOnUnref;
    char*              lineTerminator;
    size_t             lineTerminatorSize;
    CChannelBufferMode bufferMode;
    size_t             bufferSize;
    CCharsetEncoding   encoding;
};

int c_channel_get_fd (const CChannel* channel, int* descriptor)
{
    int fd;

    if (channel == NULL || channel->stream == NULL || descriptor == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    fd = _fileno (channel->stream);
#else
    fd = fileno (channel->stream);
#endif
    if (fd < 0) {
        errno = ENOTSUP;
        return -1;
    }
    *descriptor = fd;
    return 0;
}

int c_channel_get_poll_handle (const CChannel* channel, intptr_t* handle)
{
    int descriptor;

    if (handle == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_channel_get_fd (channel, &descriptor) != 0)
        return -1;
    *handle = (intptr_t)descriptor;
    return 0;
}

CSource* c_channel_watch (CContext* context, CChannel* channel, short events, CSourceFunc func, void* userData)
{
    intptr_t handle;

    if (context == NULL || channel == NULL || func == NULL || events == 0) {
        errno = EINVAL;
        return NULL;
    }
    if (c_channel_get_poll_handle (channel, &handle) != 0)
        return NULL;
    return c_source_new_poll (context, handle, events, func, userData);
}

static const char gcChannelDefaultTerminator[] = "\n";

CQuark c_channel_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-channel-error-quark");
    return quark;
}

CChannelError c_channel_error_from_errno (int errorNumber)
{
    switch (errorNumber) {
#ifdef EFBIG
    case EFBIG:
        return C_CHANNEL_ERROR_FBIG;
#endif
#ifdef EINVAL
    case EINVAL:
        return C_CHANNEL_ERROR_INVAL;
#endif
#ifdef EIO
    case EIO:
        return C_CHANNEL_ERROR_IO;
#endif
#ifdef EISDIR
    case EISDIR:
        return C_CHANNEL_ERROR_ISDIR;
#endif
#ifdef ENOSPC
    case ENOSPC:
        return C_CHANNEL_ERROR_NOSPC;
#endif
#ifdef ENXIO
    case ENXIO:
        return C_CHANNEL_ERROR_NXIO;
#endif
#if defined(EOVERFLOW) && (!defined(EFBIG) || EOVERFLOW != EFBIG)
    case EOVERFLOW:
        return C_CHANNEL_ERROR_OVERFLOW;
#endif
#ifdef EPIPE
    case EPIPE:
        return C_CHANNEL_ERROR_PIPE;
#endif
    default:
        return C_CHANNEL_ERROR_FAILED;
    }
}

static void c_channel_init_state (CChannel* channel, FILE* stream, CChannelMode mode)
{
    channel->stream = stream;
    c_ref_count_init (&channel->refCount);
    channel->readable = mode == C_CHANNEL_READ || mode == C_CHANNEL_READ_WRITE;
    channel->writable = mode != C_CHANNEL_READ;
    channel->append = mode == C_CHANNEL_APPEND;
    channel->closeOnUnref = true;
    channel->lineTerminator = (char*)gcChannelDefaultTerminator;
    channel->lineTerminatorSize = 1;
    channel->bufferMode = C_CHANNEL_BUFFER_FULL;
    channel->bufferSize = 0;
    channel->encoding = C_CHARSET_UTF8;
}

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
    c_channel_init_state (channel, channel->stream, mode);
    return channel;
}

CChannel* c_channel_ref (CChannel* channel)
{
    if (channel == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_ref_count_inc (&channel->refCount);
    return channel;
}

static void c_channel_free (CChannel* channel)
{
    if (channel->lineTerminator != gcChannelDefaultTerminator)
        c_free (channel->lineTerminator);
    c_free (channel);
}

void c_channel_unref (CChannel* channel)
{
    if (channel == NULL || !c_ref_count_dec (&channel->refCount))
        return;
    if (channel->closeOnUnref && channel->stream != NULL)
        (void)fclose (channel->stream);
    c_channel_free (channel);
}

int c_channel_set_close_on_unref (CChannel* channel, bool closeOnUnref)
{
    if (channel == NULL) {
        errno = EINVAL;
        return -1;
    }
    channel->closeOnUnref = closeOnUnref;
    return 0;
}

int c_channel_get_close_on_unref (const CChannel* channel, bool* closeOnUnref)
{
    if (channel == NULL || closeOnUnref == NULL) {
        errno = EINVAL;
        return -1;
    }
    *closeOnUnref = channel->closeOnUnref;
    return 0;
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
    c_channel_init_state (channel, stream, mode);
    return channel;
}

int c_channel_read (CChannel* channel, void* data, size_t size, size_t* transferred)
{
    size_t result;

    if (channel == NULL || channel->stream == NULL || (data == NULL && size != 0) || !channel->readable) {
        errno = EINVAL;
        return -1;
    }
    if (size == 0) {
        if (transferred != NULL)
            *transferred = 0;
        return 0;
    }
    result = fread (data, 1, size, channel->stream);
    if (transferred != NULL)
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

    if (channel == NULL || channel->stream == NULL || (data == NULL && size != 0) || !channel->writable) {
        errno = EINVAL;
        return -1;
    }
    if (size == 0) {
        if (transferred != NULL)
            *transferred = 0;
        return 0;
    }
    result = fwrite (data, 1, size, channel->stream);
    if (transferred != NULL)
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

int c_channel_get_flags (const CChannel* channel, unsigned int* flags)
{
    unsigned int result = C_CHANNEL_FLAG_NONE;
    int          descriptor;
#if defined(_WIN32)
    struct _stat status;
#else
    struct stat status;
#endif

    if (channel == NULL || channel->stream == NULL || flags == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (channel->append)
        result |= C_CHANNEL_FLAG_APPEND;
    if (channel->readable)
        result |= C_CHANNEL_FLAG_READABLE;
    if (channel->writable)
        result |= C_CHANNEL_FLAG_WRITABLE;
    if (channel->bufferMode != C_CHANNEL_BUFFER_NONE)
        result |= C_CHANNEL_FLAG_BUFFERED;
#if defined(_WIN32)
    descriptor = _fileno (channel->stream);
    if (descriptor >= 0 && _fstat (descriptor, &status) == 0 && (status.st_mode & _S_IFREG) != 0)
#else
    descriptor = fileno (channel->stream);
    if (descriptor >= 0 && fstat (descriptor, &status) == 0 && S_ISREG (status.st_mode))
#endif
        result |= C_CHANNEL_FLAG_SEEKABLE;
    *flags = result;
    return 0;
}

int c_channel_set_buffering (CChannel* channel, CChannelBufferMode mode, size_t size)
{
    int nativeMode;
    if (channel == NULL || channel->stream == NULL) {
        errno = EINVAL;
        return -1;
    }
    switch (mode) {
    case C_CHANNEL_BUFFER_NONE:
        nativeMode = _IONBF;
        break;
    case C_CHANNEL_BUFFER_FULL:
        nativeMode = _IOFBF;
        break;
    case C_CHANNEL_BUFFER_LINE:
        nativeMode = _IOLBF;
        break;
    default:
        errno = EINVAL;
        return -1;
    }
    if (setvbuf (channel->stream, NULL, nativeMode, size == 0 ? BUFSIZ : size) != 0) {
        errno = EIO;
        return -1;
    }
    channel->bufferMode = mode;
    channel->bufferSize = size;
    return 0;
}

int c_channel_set_buffered (CChannel* channel, bool buffered)
{
    return c_channel_set_buffering (channel, buffered ? C_CHANNEL_BUFFER_FULL : C_CHANNEL_BUFFER_NONE, 0);
}

int c_channel_get_buffered (const CChannel* channel, bool* buffered)
{
    if (channel == NULL || channel->stream == NULL || buffered == NULL) {
        errno = EINVAL;
        return -1;
    }
    *buffered = channel->bufferMode != C_CHANNEL_BUFFER_NONE;
    return 0;
}

int c_channel_set_buffer_size (CChannel* channel, size_t size)
{
    if (channel == NULL || channel->stream == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_channel_set_buffering (channel, channel->bufferMode, size);
}

int c_channel_get_buffer_size (const CChannel* channel, size_t* size)
{
    if (channel == NULL || channel->stream == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    *size = channel->bufferSize;
    return 0;
}

int c_channel_get_buffering (const CChannel* channel, CChannelBufferMode* mode, size_t* size)
{
    if (channel == NULL || channel->stream == NULL || mode == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    *mode = channel->bufferMode;
    *size = channel->bufferSize;
    return 0;
}

static bool c_channel_encoding_valid (CCharsetEncoding encoding)
{
    return encoding >= C_CHARSET_ASCII && encoding <= C_CHARSET_ISO_8859_9;
}

int c_channel_set_encoding (CChannel* channel, CCharsetEncoding encoding)
{
    if (channel == NULL || channel->stream == NULL || !c_channel_encoding_valid (encoding)) {
        errno = EINVAL;
        return -1;
    }
    channel->encoding = encoding;
    return 0;
}

int c_channel_get_encoding (const CChannel* channel, CCharsetEncoding* encoding)
{
    if (channel == NULL || channel->stream == NULL || encoding == NULL) {
        errno = EINVAL;
        return -1;
    }
    *encoding = channel->encoding;
    return 0;
}

int c_channel_set_line_terminator (CChannel* channel, CStringView terminator)
{
    char* copy = NULL;

    if (channel == NULL || channel->stream == NULL || (terminator.data == NULL && terminator.size != 0) ||
        (terminator.data != NULL && terminator.size == 0)) {
        errno = EINVAL;
        return -1;
    }
    if (terminator.data != NULL) {
        copy = (char*)c_malloc (terminator.size);
        if (copy == NULL)
            return -1;
        memcpy (copy, terminator.data, terminator.size);
    }
    if (channel->lineTerminator != gcChannelDefaultTerminator)
        c_free (channel->lineTerminator);
    channel->lineTerminator = copy;
    channel->lineTerminatorSize = terminator.size;
    return 0;
}

int c_channel_get_line_terminator (const CChannel* channel, CStringView* terminator)
{
    if (channel == NULL || channel->stream == NULL || terminator == NULL) {
        errno = EINVAL;
        return -1;
    }
    terminator->data = channel->lineTerminator;
    terminator->size = channel->lineTerminatorSize;
    return 0;
}

int c_channel_read_char (CChannel* channel, unsigned char* value)
{
    int character;
    if (channel == NULL || channel->stream == NULL || !channel->readable) {
        errno = EINVAL;
        return -1;
    }
    character = fgetc (channel->stream);
    if (character == EOF) {
        errno = feof (channel->stream) != 0 ? ENOENT : EIO;
        return -1;
    }
    if (value != NULL)
        *value = (unsigned char)character;
    return 0;
}

int c_channel_read_to_end (CChannel* channel, char** data, size_t* size)
{
    char*  result = NULL;
    size_t length = 0;
    size_t capacity = 0;
    size_t transferred;
    char   chunk[4096];
    if (channel == NULL || channel->stream == NULL || !channel->readable || data == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        if (c_channel_read (channel, chunk, sizeof (chunk), &transferred) != 0) {
            c_free (result);
            return -1;
        }
        if (transferred != 0) {
            if (length > SIZE_MAX - transferred - 1) {
                c_free (result);
                errno = EOVERFLOW;
                return -1;
            }
            if (length + transferred + 1 > capacity) {
                size_t newCapacity = capacity == 0 ? 4096 : capacity;
                char*  newResult;
                while (newCapacity < length + transferred + 1) {
                    if (newCapacity > SIZE_MAX / 2) {
                        newCapacity = length + transferred + 1;
                        break;
                    }
                    newCapacity *= 2;
                }
                newResult = (char*)c_realloc (result, newCapacity);
                if (newResult == NULL) {
                    c_free (result);
                    return -1;
                }
                result = newResult;
                capacity = newCapacity;
            }
            memcpy (result + length, chunk, transferred);
            length += transferred;
        }
        if (transferred < sizeof (chunk))
            break;
    }
    if (result == NULL) {
        result = (char*)c_malloc (1);
        if (result == NULL)
            return -1;
    }
    result[length] = '\0';
    *data = result;
    if (size != NULL)
        *size = length;
    return 0;
}

int c_channel_read_line (CChannel* channel, char** line, size_t* length)
{
    return c_channel_read_line_full (channel, line, length, NULL);
}

static int c_channel_line_append (char** result, size_t* size, size_t* capacity, char character)
{
    char* newResult;

    if (*size == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    if (*size + 1 >= *capacity) {
        size_t newCapacity = *capacity == 0 ? 64 : *capacity * 2;

        if (newCapacity <= *capacity || newCapacity > SIZE_MAX - 1) {
            errno = EOVERFLOW;
            return -1;
        }
        newResult = (char*)c_realloc (*result, newCapacity);
        if (newResult == NULL)
            return -1;
        *result = newResult;
        *capacity = newCapacity;
    }
    (*result)[(*size)++] = character;
    return 0;
}

int c_channel_read_line_full (CChannel* channel, char** line, size_t* length, size_t* terminatorPosition)
{
    char*  result = NULL;
    size_t size = 0;
    size_t capacity = 0;
    size_t foundTerminator = SIZE_MAX;
    int    character;

    if (channel == NULL || channel->stream == NULL || !channel->readable || line == NULL) {
        errno = EINVAL;
        return -1;
    }
    while ((character = fgetc (channel->stream)) != EOF) {
        if (c_channel_line_append (&result, &size, &capacity, (char)character) != 0) {
            c_free (result);
            return -1;
        }
        if (channel->lineTerminator == NULL) {
            if (character == '\n') {
                foundTerminator = size - 1;
                break;
            }
            if (character == '\r') {
                int next = fgetc (channel->stream);

                foundTerminator = size - 1;
                if (next == '\n') {
                    if (c_channel_line_append (&result, &size, &capacity, (char)next) != 0) {
                        c_free (result);
                        return -1;
                    }
                } else if (next != EOF && ungetc (next, channel->stream) == EOF) {
                    c_free (result);
                    errno = EIO;
                    return -1;
                }
                break;
            }
        } else if (size >= channel->lineTerminatorSize &&
                   memcmp (result + size - channel->lineTerminatorSize, channel->lineTerminator,
                           channel->lineTerminatorSize) == 0) {
            foundTerminator = size - channel->lineTerminatorSize;
            break;
        }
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
    if (length != NULL)
        *length = size;
    if (terminatorPosition != NULL)
        *terminatorPosition = foundTerminator;
    return 0;
}

int c_channel_read_line_utf8 (CChannel* channel, CCharsetEncoding encoding, char** line, size_t* length)
{
    char*  source = NULL;
    char*  result = NULL;
    size_t sourceLength;
    size_t required;

    if (line == NULL) {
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
    if (length != NULL)
        *length = required;
    return 0;
}

int c_channel_read_line_to_utf8 (CChannel* channel, char** line, size_t* length)
{
    if (channel == NULL || channel->stream == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_channel_read_line_utf8 (channel, channel->encoding, line, length);
}

int c_channel_write_utf8 (CChannel* channel, CCharsetEncoding encoding, CStringView text, size_t* transferred)
{
    char*  encoded = NULL;
    size_t required;
    int    result;

    if (text.data == NULL && text.size != 0) {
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

int c_channel_write_string (CChannel* channel, CStringView text, size_t* transferred)
{
    if (channel == NULL || channel->stream == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_channel_write_utf8 (channel, channel->encoding, text, transferred);
}

bool c_channel_close (CChannel* channel)
{
    bool result;

    if (channel == NULL) {
        return true;
    }
    result = channel->stream == NULL || fclose (channel->stream) == 0;
    if (!result)
        errno = EIO;
    channel->stream = NULL;
    c_channel_unref (channel);
    return result;
}
