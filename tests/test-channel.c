#include <clib/channel.h>
#include <clib/memory.h>

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

int main (void)
{
    const char         path[] = "clib-test-channel.bin";
    const char         lifecyclePath[] = "clib-test-channel-lifecycle.bin";
    const char         expected[] = "channel";
    const char         invalidUtf8[] = {(char)0xff};
    char               buffer[sizeof (expected)] = {0};
    char*              line = NULL;
    char*              preservedLine = (char*)"preserved";
    CChannel*          channel;
    CStringView        emptyText = {NULL, 0};
    CStringView        invalidText = {NULL, 1};
    CCharsetEncoding   encoding;
    CChannelBufferMode bufferMode;
    CStringView        autoTerminator = {NULL, 0};
    CStringView        lineTerminator;
    size_t             bufferSize;
    size_t             transferred;
    size_t             terminatorPosition;
    unsigned int       flags;
    long               offset;
    intptr_t           pollHandle;
    int                channelFd;
    bool               buffered;

    assert (c_channel_error_quark () != 0);
    assert (c_channel_error_from_errno (EINVAL) == C_CHANNEL_ERROR_INVAL);
    assert (c_channel_error_from_errno (EIO) == C_CHANNEL_ERROR_IO);
#ifdef EFBIG
    assert (c_channel_error_from_errno (EFBIG) == C_CHANNEL_ERROR_FBIG);
#endif
#ifdef EISDIR
    assert (c_channel_error_from_errno (EISDIR) == C_CHANNEL_ERROR_ISDIR);
#endif
#ifdef ENOSPC
    assert (c_channel_error_from_errno (ENOSPC) == C_CHANNEL_ERROR_NOSPC);
#endif
#ifdef ENXIO
    assert (c_channel_error_from_errno (ENXIO) == C_CHANNEL_ERROR_NXIO);
#endif
#if defined(EOVERFLOW) && (!defined(EFBIG) || EOVERFLOW != EFBIG)
    assert (c_channel_error_from_errno (EOVERFLOW) == C_CHANNEL_ERROR_OVERFLOW);
#endif
#ifdef EPIPE
    assert (c_channel_error_from_errno (EPIPE) == C_CHANNEL_ERROR_PIPE);
#endif
    assert (c_channel_error_from_errno (0) == C_CHANNEL_ERROR_FAILED);

    remove (path);
    remove (lifecyclePath);
    channel = c_channel_open (path, C_CHANNEL_WRITE);
    if (channel == NULL) {
        remove (path);
        return 1;
    }
    if (c_channel_get_flags (channel, &flags) != 0 ||
        (flags & (C_CHANNEL_FLAG_WRITABLE | C_CHANNEL_FLAG_SEEKABLE)) !=
            (C_CHANNEL_FLAG_WRITABLE | C_CHANNEL_FLAG_SEEKABLE) ||
        (flags & C_CHANNEL_FLAG_READABLE) != 0 || c_channel_get_line_terminator (channel, &lineTerminator) != 0 ||
        lineTerminator.size != 1 || memcmp (lineTerminator.data, "\n", 1) != 0) {
        c_channel_close (channel);
        remove (path);
        return 43;
    }
    if (c_channel_get_buffered (channel, &buffered) != 0 || !buffered ||
        c_channel_get_buffering (channel, &bufferMode, &bufferSize) != 0 || bufferMode != C_CHANNEL_BUFFER_FULL ||
        bufferSize != 0 || c_channel_set_buffering (channel, C_CHANNEL_BUFFER_LINE, 128) != 0 ||
        c_channel_get_buffer_size (channel, &bufferSize) != 0 || bufferSize != 128 ||
        c_channel_set_buffer_size (channel, 256) != 0 ||
        c_channel_get_buffering (channel, &bufferMode, &bufferSize) != 0 || bufferMode != C_CHANNEL_BUFFER_LINE ||
        bufferSize != 256 || c_channel_get_buffered (channel, &buffered) != 0 || !buffered ||
        c_channel_set_buffered (channel, false) != 0 || c_channel_get_buffered (channel, &buffered) != 0 || buffered ||
        c_channel_get_buffering (channel, &bufferMode, &bufferSize) != 0 || bufferMode != C_CHANNEL_BUFFER_NONE ||
        c_channel_get_flags (channel, &flags) != 0 || (flags & C_CHANNEL_FLAG_BUFFERED) != 0 ||
        c_channel_set_buffered (channel, true) != 0 || c_channel_set_buffer_size (channel, 512) != 0 ||
        c_channel_get_buffering (channel, &bufferMode, &bufferSize) != 0 || bufferMode != C_CHANNEL_BUFFER_FULL ||
        bufferSize != 512) {
        c_channel_close (channel);
        remove (path);
        return 40;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_write (channel, NULL, 1, &transferred) != -1 || errno != EINVAL || transferred != 23 ||
        c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 28;
    }
    errno = 0;
    if (c_channel_write (channel, expected, 1, NULL) != 0 || errno != 0 || c_channel_tell (channel, &offset) != 0 ||
        offset != 1 || c_channel_seek (channel, 0, SEEK_SET) != 0) {
        c_channel_close (channel);
        remove (path);
        return 68;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_read (channel, buffer, 1, &transferred) != -1 || errno != EINVAL || transferred != 23 ||
        c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 30;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_write (channel, NULL, 0, &transferred) != 0 || errno != 0 || transferred != 0 ||
        c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 36;
    }
    errno = 0;
    if (c_channel_write (channel, NULL, 0, NULL) != 0 || errno != 0 || c_channel_tell (channel, &offset) != 0 ||
        offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 69;
    }
    if (c_channel_write (channel, expected, sizeof (expected) - 1, &transferred) != 0 ||
        transferred != sizeof (expected) - 1 || !c_channel_close (channel)) {
        remove (path);
        return 1;
    }
    remove (lifecyclePath);
    channel = c_channel_open (lifecyclePath, C_CHANNEL_WRITE);
    if (channel == NULL || c_channel_ref (channel) != channel || c_channel_set_close_on_unref (channel, false) != 0) {
        c_channel_close (channel);
        remove (path);
        return 47;
    }
    {
        bool closeOnUnref = true;

        if (c_channel_get_close_on_unref (channel, &closeOnUnref) != 0 || closeOnUnref ||
            c_channel_set_close_on_unref (channel, true) != 0 ||
            c_channel_get_close_on_unref (channel, &closeOnUnref) != 0 || !closeOnUnref) {
            c_channel_close (channel);
            c_channel_unref (channel);
            remove (lifecyclePath);
            remove (path);
            return 48;
        }
    }
    c_channel_unref (channel);
    if (c_channel_write (channel, "ref", 3, &transferred) != 0 || transferred != 3) {
        c_channel_close (channel);
        remove (lifecyclePath);
        remove (path);
        return 49;
    }
    c_channel_unref (channel);
    channel = c_channel_open (lifecyclePath, C_CHANNEL_READ);
    if (channel == NULL || c_channel_read (channel, buffer, 3, &transferred) != 0 || transferred != 3 ||
        memcmp (buffer, "ref", 3) != 0 || !c_channel_close (channel)) {
        c_channel_close (channel);
        remove (lifecyclePath);
        remove (path);
        return 50;
    }
    remove (lifecyclePath);
    channel = c_channel_open (path, C_CHANNEL_READ);
    if (channel == NULL) {
        remove (path);
        return 2;
    }
    if (c_channel_get_flags (channel, &flags) != 0 ||
        (flags & (C_CHANNEL_FLAG_READABLE | C_CHANNEL_FLAG_SEEKABLE)) !=
            (C_CHANNEL_FLAG_READABLE | C_CHANNEL_FLAG_SEEKABLE) ||
        (flags & C_CHANNEL_FLAG_WRITABLE) != 0) {
        c_channel_close (channel);
        remove (path);
        return 44;
    }
    if (c_channel_get_poll_handle (channel, &pollHandle) != 0 || pollHandle < 0 ||
        c_channel_get_fd (channel, &channelFd) != 0 || channelFd < 0 || (intptr_t)channelFd != pollHandle) {
        c_channel_close (channel);
        remove (path);
        return 39;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_read (channel, NULL, 0, &transferred) != 0 || errno != 0 || transferred != 0 ||
        c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 37;
    }
    errno = 0;
    if (c_channel_read (channel, NULL, 0, NULL) != 0 || errno != 0 || c_channel_tell (channel, &offset) != 0 ||
        offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 66;
    }
    errno = 0;
    if (c_channel_read (channel, buffer, 1, NULL) != 0 || errno != 0 || buffer[0] != expected[0] ||
        c_channel_tell (channel, &offset) != 0 || offset != 1 || c_channel_seek (channel, 0, SEEK_SET) != 0) {
        c_channel_close (channel);
        remove (path);
        return 67;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_read_line (channel, NULL, &transferred) != -1 || errno != EINVAL || transferred != 23) {
        c_channel_close (channel);
        remove (path);
        return 24;
    }
    errno = 0;
    if (c_channel_tell (channel, NULL) != -1 || errno != EINVAL) {
        c_channel_close (channel);
        remove (path);
        return 25;
    }
    if (c_channel_read (channel, buffer, sizeof (expected) - 1, &transferred) != 0 ||
        transferred != sizeof (expected) - 1 || memcmp (buffer, expected, transferred) != 0) {
        remove (path);
        return 2;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_read (channel, buffer, 1, &transferred) != 0 || errno != 0 || transferred != 0 ||
        !c_channel_eof (channel) || c_channel_tell (channel, &offset) != 0 || offset != (long)(sizeof (expected) - 1)) {
        c_channel_close (channel);
        remove (path);
        return 35;
    }
    errno = 0;
    if (c_channel_seek (channel, 0, 99) != -1 || errno != EINVAL || c_channel_tell (channel, &offset) != 0 ||
        offset != (long)(sizeof (expected) - 1)) {
        c_channel_close (channel);
        remove (path);
        return 29;
    }
    errno = 0;
    if (c_channel_seek (channel, -1, SEEK_SET) != -1 || errno != EIO || c_channel_tell (channel, &offset) != 0 ||
        offset != (long)(sizeof (expected) - 1)) {
        c_channel_close (channel);
        remove (path);
        return 34;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_write (channel, "x", 1, &transferred) != -1 || errno != EINVAL || transferred != 23 ||
        c_channel_tell (channel, &offset) != 0 || offset != (long)(sizeof (expected) - 1)) {
        c_channel_close (channel);
        remove (path);
        return 31;
    }
    errno = 0;
    if (c_channel_flush (channel) != -1 || errno != EINVAL || c_channel_tell (channel, &offset) != 0 ||
        offset != (long)(sizeof (expected) - 1)) {
        c_channel_close (channel);
        remove (path);
        return 32;
    }
    if (!c_channel_close (channel)) {
        remove (path);
        return 2;
    }
    channel = c_channel_open (path, C_CHANNEL_WRITE);
    if (channel == NULL || c_channel_write (channel, "firstENDsecond", 14, &transferred) != 0 || transferred != 14 ||
        c_channel_flush (channel) != 0 || c_channel_close (channel) == false) {
        c_channel_close (channel);
        remove (path);
        return 4;
    }
    channel = c_channel_open (path, C_CHANNEL_READ);
    if (channel == NULL || c_channel_set_line_terminator (channel, c_string_view_from_cstr ("END")) != 0 ||
        c_channel_get_line_terminator (channel, &lineTerminator) != 0 || lineTerminator.size != 3 ||
        memcmp (lineTerminator.data, "END", 3) != 0 ||
        c_channel_read_line_full (channel, &line, &transferred, &terminatorPosition) != 0 || transferred != 8 ||
        terminatorPosition != 5 || strcmp (line, "firstEND") != 0 || c_channel_eof (channel) ||
        c_channel_seek (channel, 0, SEEK_SET) != 0) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 5;
    }
    c_free (line);
    line = NULL;
    assert (c_channel_tell (channel, &offset) == 0 && offset == 0);
    terminatorPosition = 24;
    if (c_channel_read_line_full (channel, &line, NULL, &terminatorPosition) != 0 || strcmp (line, "firstEND") != 0 ||
        terminatorPosition != 5) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 60;
    }
    c_free (line);
    line = NULL;
    if (c_channel_read_line (channel, &line, NULL) != 0 || strcmp (line, "second") != 0) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 61;
    }
    c_free (line);
    line = NULL;
    if (c_channel_seek (channel, 0, SEEK_SET) != 0) {
        c_channel_close (channel);
        remove (path);
        return 62;
    }
    assert (c_channel_tell (channel, &offset) == 0 && offset == 0);
    if (c_channel_read_line_full (channel, &line, &transferred, &terminatorPosition) != 0 ||
        strcmp (line, "firstEND") != 0 || terminatorPosition != 5) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 5;
    }
    c_free (line);
    line = NULL;
    assert (c_channel_tell (channel, &offset) == 0 && offset == 8);
    if (c_channel_read_line_full (channel, &line, &transferred, &terminatorPosition) != 0 ||
        strcmp (line, "second") != 0 || transferred != 6 || terminatorPosition != SIZE_MAX) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 45;
    }
    c_free (line);
    line = NULL;
    line = preservedLine;
    transferred = 23;
    terminatorPosition = 24;
    errno = 0;
    if (c_channel_read_line_full (channel, &line, &transferred, &terminatorPosition) == 0 || errno != ENOENT ||
        line != preservedLine || transferred != 23 || terminatorPosition != 24 || !c_channel_eof (channel)) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 6;
    }
    if (c_channel_get_flags (channel, &flags) != 0 || !c_channel_eof (channel)) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 46;
    }
    c_channel_close (channel);
    channel = c_channel_open (path, C_CHANNEL_WRITE);
    if (channel == NULL || c_channel_write (channel, "one\r\ntwo\rthree\nfour", 19, &transferred) != 0 ||
        transferred != 19 || c_channel_flush (channel) != 0 || !c_channel_close (channel)) {
        c_channel_close (channel);
        remove (path);
        return 70;
    }
    channel = c_channel_open (path, C_CHANNEL_READ);
    if (channel == NULL || c_channel_set_line_terminator (channel, autoTerminator) != 0 ||
        c_channel_get_line_terminator (channel, &lineTerminator) != 0 || lineTerminator.data != NULL ||
        lineTerminator.size != 0) {
        c_channel_close (channel);
        remove (path);
        return 71;
    }
    if (c_channel_read_line_full (channel, &line, &transferred, &terminatorPosition) != 0 ||
        strcmp (line, "one\r\n") != 0 || transferred != 5 || terminatorPosition != 3) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 72;
    }
    c_free (line);
    line = NULL;
    if (c_channel_read_line_full (channel, &line, &transferred, &terminatorPosition) != 0 ||
        strcmp (line, "two\r") != 0 || transferred != 4 || terminatorPosition != 3) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 73;
    }
    c_free (line);
    line = NULL;
    if (c_channel_read_line_full (channel, &line, &transferred, &terminatorPosition) != 0 ||
        strcmp (line, "three\n") != 0 || transferred != 6 || terminatorPosition != 5) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 74;
    }
    c_free (line);
    line = NULL;
    if (c_channel_read_line_full (channel, &line, &transferred, &terminatorPosition) != 0 ||
        strcmp (line, "four") != 0 || transferred != 4 || terminatorPosition != SIZE_MAX) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 75;
    }
    c_free (line);
    line = NULL;
    c_channel_close (channel);
    channel = c_channel_open (path, C_CHANNEL_READ_WRITE);
    if (channel == NULL || c_channel_read (channel, buffer, 5, &transferred) != 0 || transferred != 5 ||
        memcmp (buffer, "one\r\n", 5) != 0 || c_channel_seek (channel, 0, SEEK_END) != 0 ||
        c_channel_write (channel, "!", 1, &transferred) != 0 || transferred != 1 || !c_channel_close (channel)) {
        c_channel_close (channel);
        remove (path);
        return 7;
    }
    {
        int descriptor;
#if defined(_WIN32)
        descriptor = _open (path, _O_RDONLY | _O_BINARY);
#else
        descriptor = open (path, O_RDONLY);
#endif
        if (descriptor < 0 || (channel = c_channel_open_fd (descriptor, C_CHANNEL_READ)) == NULL ||
            c_channel_read (channel, buffer, 5, &transferred) != 0 || transferred != 5 ||
            memcmp (buffer, "one\r\n", 5) != 0 || !c_channel_close (channel)) {
#if defined(_WIN32)
            _close (descriptor);
#else
            close (descriptor);
#endif
            remove (path);
            return 8;
        }
#if defined(_WIN32)
        if (_close (descriptor) != 0) {
#else
        if (close (descriptor) != 0) {
#endif
            remove (path);
            return 8;
        }
    }
    channel = c_channel_open (path, C_CHANNEL_WRITE);
    if (channel == NULL || c_channel_get_encoding (channel, &encoding) != 0 || encoding != C_CHARSET_UTF8 ||
        c_channel_set_encoding (channel, C_CHARSET_WINDOWS_1252) != 0 ||
        c_channel_write_string (channel, c_string_view_from_cstr ("Euro: €\n"), &transferred) != 0 ||
        transferred != 8 || !c_channel_close (channel)) {
        c_channel_close (channel);
        remove (path);
        return 41;
    }
    channel = c_channel_open (path, C_CHANNEL_READ);
    if (channel == NULL || c_channel_set_encoding (channel, C_CHARSET_WINDOWS_1252) != 0 ||
        c_channel_read_line_to_utf8 (channel, &line, &transferred) != 0 || strcmp (line, "Euro: €\n") != 0 ||
        transferred != 10 || !c_channel_close (channel)) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 42;
    }
    c_free (line);
    line = NULL;
    channel = c_channel_open (path, C_CHANNEL_READ);
    if (channel == NULL || c_channel_set_encoding (channel, C_CHARSET_WINDOWS_1252) != 0 ||
        c_channel_read_line_to_utf8 (channel, &line, NULL) != 0 || strcmp (line, "Euro: €\n") != 0 ||
        !c_channel_close (channel)) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 63;
    }
    c_free (line);
    line = NULL;

    channel = c_channel_open (path, C_CHANNEL_WRITE);
    transferred = 23;
    errno = 0;
    if (channel == NULL || c_channel_write_utf8 (channel, C_CHARSET_WINDOWS_1252, emptyText, &transferred) != 0 ||
        errno != 0 || transferred != 0 || c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 38;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_write_utf8 (channel, C_CHARSET_WINDOWS_1252, c_string_view_from_data (invalidUtf8, 1),
                              &transferred) != -1 ||
        errno != EILSEQ || transferred != 23 || c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 39;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_write_utf8 (channel, (CCharsetEncoding)99, c_string_view_from_cstr ("x"), &transferred) != -1 ||
        errno != EINVAL || transferred != 23 || c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 40;
    }
    transferred = 23;
    errno = 0;
    if (channel == NULL || c_channel_write_utf8 (channel, C_CHARSET_WINDOWS_1252, invalidText, &transferred) != -1 ||
        errno != EINVAL || transferred != 23 || c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 10;
    }
    if (c_channel_write_utf8 (channel, C_CHARSET_WINDOWS_1252, c_string_view_from_cstr ("Euro: €\n"), NULL) != 0 ||
        c_channel_tell (channel, &offset) != 0 || offset != 8 || c_channel_seek (channel, 0, SEEK_SET) != 0) {
        c_channel_close (channel);
        remove (path);
        return 10;
    }
    if (c_channel_write_utf8 (channel, C_CHARSET_WINDOWS_1252, c_string_view_from_cstr ("Euro: €\n"), &transferred) !=
            0 ||
        transferred != 8 || !c_channel_close (channel)) {
        c_channel_close (channel);
        remove (path);
        return 10;
    }
    channel = c_channel_open (path, C_CHANNEL_READ);
    line = preservedLine;
    transferred = 23;
    errno = 0;
    if (channel == NULL || c_channel_read_line_utf8 (channel, C_CHARSET_WINDOWS_1252, NULL, &transferred) != -1 ||
        errno != EINVAL || transferred != 23 || c_channel_tell (channel, &offset) != 0 || offset != 0) {
        c_channel_close (channel);
        remove (path);
        return 27;
    }
    line = NULL;
    if (c_channel_read_line_utf8 (channel, C_CHARSET_WINDOWS_1252, &line, NULL) != 0 ||
        strcmp (line, "Euro: €\n") != 0) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 64;
    }
    c_free (line);
    line = NULL;
    if (c_channel_seek (channel, 0, SEEK_SET) != 0) {
        c_channel_close (channel);
        remove (path);
        return 65;
    }
    if (c_channel_read_line_utf8 (channel, C_CHARSET_WINDOWS_1252, &line, &transferred) != 0 ||
        strcmp (line, "Euro: €\n") != 0) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 9;
    }
    c_free (line);
    line = preservedLine;
    transferred = 23;
    errno = 0;
    if (c_channel_seek (channel, 0, SEEK_END) != 0 ||
        c_channel_read_line_utf8 (channel, C_CHARSET_WINDOWS_1252, &line, &transferred) == 0 || errno != ENOENT ||
        line != preservedLine || transferred != 23 || !c_channel_eof (channel)) {
        c_channel_close (channel);
        remove (path);
        return 33;
    }
    line = NULL;
    c_channel_close (channel);
    {
        const unsigned char invalid[] = {0xffU, '\n'};

        channel = c_channel_open (path, C_CHANNEL_WRITE);
        if (channel == NULL || c_channel_write (channel, invalid, sizeof (invalid), &transferred) != 0 ||
            transferred != sizeof (invalid) || !c_channel_close (channel)) {
            c_channel_close (channel);
            remove (path);
            return 18;
        }
        channel = c_channel_open (path, C_CHANNEL_READ);
        line = preservedLine;
        transferred = 23;
        errno = 0;
        if (channel == NULL || c_channel_read_line_utf8 (channel, C_CHARSET_UTF8, &line, &transferred) != -1 ||
            errno != EILSEQ || line != preservedLine || transferred != 23) {
            c_channel_close (channel);
            remove (path);
            return 19;
        }
        c_channel_close (channel);
    }
    remove (path);
    errno = 0;
    if (c_channel_open (NULL, C_CHANNEL_READ) != NULL || errno != EINVAL) {
        return 10;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_read (NULL, buffer, 1, &transferred) != -1 || errno != EINVAL || transferred != 23) {
        return 11;
    }
    transferred = 23;
    line = preservedLine;
    errno = 0;
    if (c_channel_read_line (NULL, &line, &transferred) != -1 || errno != EINVAL || line != preservedLine ||
        transferred != 23) {
        return 12;
    }
    transferred = 23;
    line = preservedLine;
    errno = 0;
    if (c_channel_read_line_utf8 (NULL, C_CHARSET_UTF8, &line, &transferred) != -1 || errno != EINVAL ||
        line != preservedLine || transferred != 23) {
        return 13;
    }
    channel = c_channel_open (path, C_CHANNEL_WRITE);
    if (channel == NULL || c_channel_set_buffering (channel, C_CHANNEL_BUFFER_FULL, 128) != 0 ||
        c_channel_write (channel, "one||two||tail", 14, &transferred) != 0 || !c_channel_close (channel)) {
        c_channel_close (channel);
        remove (path);
        return 40;
    }
    channel = c_channel_open (path, C_CHANNEL_READ);
    if (channel == NULL || c_channel_set_line_terminator (channel, c_string_view_from_cstr ("||")) != 0 ||
        c_channel_read_line (channel, &line, &transferred) != 0 || transferred != 5 || strcmp (line, "one||") != 0) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 41;
    }
    c_free (line);
    line = NULL;
    if (c_channel_read_char (channel, (unsigned char*)buffer) != 0 || buffer[0] != 't' ||
        c_channel_read_char (channel, NULL) != 0 || c_channel_read_to_end (channel, &line, &transferred) != 0 ||
        transferred != 7 || strcmp (line, "o||tail") != 0) {
        c_free (line);
        c_channel_close (channel);
        remove (path);
        return 42;
    }
    c_free (line);
    c_channel_close (channel);
    channel = c_channel_open (path, C_CHANNEL_READ);
    line = preservedLine;
    errno = 0;
    if (channel == NULL || c_channel_read_to_end (channel, &line, NULL) != 0 || strcmp (line, "one||two||tail") != 0) {
        c_free (line == preservedLine ? NULL : line);
        c_channel_close (channel);
        remove (path);
        return 43;
    }
    c_free (line);
    c_channel_close (channel);
    transferred = 23;
    errno = 0;
    if (c_channel_write (NULL, "x", 1, &transferred) != -1 || errno != EINVAL || transferred != 23) {
        return 14;
    }
    transferred = 23;
    errno = 0;
    if (c_channel_write_utf8 (NULL, C_CHARSET_UTF8, c_string_view_from_cstr ("x"), &transferred) != -1 ||
        errno != EINVAL || transferred != 23) {
        return 15;
    }
    offset = 23;
    errno = 0;
    if (c_channel_tell (NULL, &offset) != -1 || errno != EINVAL || offset != 23) {
        return 16;
    }
    errno = 0;
    if (c_channel_seek (NULL, 0, SEEK_SET) != -1 || errno != EINVAL) {
        return 17;
    }
    errno = 0;
    if (c_channel_open (path, (CChannelMode)99) != NULL || errno != EINVAL) {
        return 20;
    }
    errno = 0;
    if (c_channel_open_fd (-1, C_CHANNEL_READ) != NULL || errno != EINVAL) {
        return 21;
    }
    errno = 0;
    if (c_channel_open_fd (0, (CChannelMode)99) != NULL || errno != EINVAL) {
        return 22;
    }
    errno = 0;
    if (c_channel_ref (NULL) != NULL || errno != EINVAL) {
        return 51;
    }
    c_channel_unref (NULL);
    errno = 0;
    if (c_channel_set_close_on_unref (NULL, true) != -1 || errno != EINVAL) {
        return 52;
    }
    errno = 0;
    if (c_channel_get_close_on_unref (NULL, NULL) != -1 || errno != EINVAL) {
        return 53;
    }
    errno = 0;
    if (c_channel_set_buffered (NULL, true) != -1 || errno != EINVAL) {
        return 70;
    }
    errno = 0;
    if (c_channel_get_buffered (NULL, &buffered) != -1 || errno != EINVAL) {
        return 71;
    }
    errno = 0;
    if (c_channel_set_buffer_size (NULL, 64) != -1 || errno != EINVAL) {
        return 72;
    }
    errno = 0;
    if (c_channel_get_buffer_size (NULL, &bufferSize) != -1 || errno != EINVAL) {
        return 73;
    }
    return 0;
}
