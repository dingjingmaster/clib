#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX fdopen declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "file.h"

#include "internal/portability/atomic.h"

#include <clib/memory.h>
#include <clib/quark.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#if !defined(_WIN32)
static CFileType c_file_type_from_mode (mode_t mode)
{
    if (S_ISREG (mode)) {
        return C_FILE_TYPE_REGULAR;
    }
    if (S_ISDIR (mode)) {
        return C_FILE_TYPE_DIRECTORY;
    }
#if defined(S_ISLNK)
    if (S_ISLNK (mode)) {
        return C_FILE_TYPE_SYMLINK;
    }
#endif
    return C_FILE_TYPE_SPECIAL;
}
#endif

static CInternalAtomicUint32 gsFileTemporaryCounter;

CQuark c_file_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-file-error-quark");
    return quark;
}

CFileError c_file_error_from_errno (int errorNumber)
{
    switch (errorNumber) {
    case EEXIST:
        return C_FILE_ERROR_EXIST;
    case EISDIR:
        return C_FILE_ERROR_IS_DIRECTORY;
    case ENOENT:
        return C_FILE_ERROR_NOT_FOUND;
    case EACCES:
    case EPERM:
        return C_FILE_ERROR_PERMISSION_DENIED;
    case EMFILE:
    case ENFILE:
        return C_FILE_ERROR_TOO_MANY_OPEN_FILES;
    case ENAMETOOLONG:
        return C_FILE_ERROR_FILENAME_TOO_LONG;
    default:
        return C_FILE_ERROR_FAILED;
    }
}

int c_file_query_type (const char* path, bool follow, CFileType* type)
{
#if defined(_WIN32)
    DWORD attributes;

    if (path == NULL || type == NULL) {
        errno = EINVAL;
        return -1;
    }
    attributes = GetFileAttributesA (path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        errno = EIO;
        return -1;
    }
    if ((attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
        *type = C_FILE_TYPE_REPARSE;
    } else if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        *type = C_FILE_TYPE_DIRECTORY;
    } else {
        *type = C_FILE_TYPE_REGULAR;
    }
    (void)follow;
    return 0;
#else
    struct stat status;

    if (path == NULL || type == NULL) {
        errno = EINVAL;
        return -1;
    }
    if ((follow ? stat (path, &status) : lstat (path, &status)) != 0) {
        return -1;
    }
    *type = c_file_type_from_mode (status.st_mode);
    return 0;
#endif
}

int c_file_read_link (const char* path, char** target)
{
#if defined(_WIN32)
    if (path == NULL || target == NULL) {
        errno = EINVAL;
        return -1;
    }
    errno = ENOTSUP;
    return -1;
#else
    char*   buffer;
    size_t  bufferSize;
    ssize_t readSize;

    if (path == NULL || target == NULL) {
        errno = EINVAL;
        return -1;
    }
    bufferSize = 256;
    while (true) {
        buffer = (char*)c_malloc (bufferSize);
        if (buffer == NULL) {
            return -1;
        }
        readSize = readlink (path, buffer, bufferSize);
        if (readSize < 0) {
            int savedErrno = errno;
            c_free (buffer);
            errno = savedErrno;
            return -1;
        }
        if ((size_t)readSize < bufferSize) {
            buffer[readSize] = '\0';
            *target = buffer;
            return 0;
        }
        c_free (buffer);
        if (bufferSize > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }
        bufferSize *= 2;
    }
#endif
}

int c_file_read_all (const char* path, void** data, size_t* size)
{
    FILE*     stream;
    long      length;
    void*     buffer;
    size_t    readSize;
    CFileType type;

    if (path == NULL || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_file_query_type (path, true, &type) != 0)
        return -1;
    if (type != C_FILE_TYPE_REGULAR) {
        errno = EINVAL;
        return -1;
    }
    stream = fopen (path, "rb");
    if (stream == NULL) {
        return -1;
    }
    if (fseek (stream, 0, SEEK_END) != 0) {
        fclose (stream);
        return -1;
    }
    length = ftell (stream);
    if (length < 0 || fseek (stream, 0, SEEK_SET) != 0) {
        fclose (stream);
        errno = EIO;
        return -1;
    }
    buffer = c_malloc ((size_t)length == 0 ? 1 : (size_t)length);
    if (buffer == NULL) {
        fclose (stream);
        return -1;
    }
    readSize = fread (buffer, 1, (size_t)length, stream);
    if (readSize != (size_t)length || ferror (stream) != 0) {
        c_free (buffer);
        fclose (stream);
        errno = EIO;
        return -1;
    }
    if (fclose (stream) != 0) {
        c_free (buffer);
        return -1;
    }
    *data = buffer;
    *size = (size_t)length;
    return 0;
}

int c_file_write_all (const char* path, const void* data, size_t size)
{
    FILE* stream;

    if (path == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return -1;
    }
    stream = fopen (path, "wb");
    if (stream == NULL) {
        return -1;
    }
    if (size != 0 && fwrite (data, 1, size, stream) != size) {
        (void)fclose (stream);
        errno = EIO;
        return -1;
    }
    if (fclose (stream) != 0) {
        return -1;
    }
    return 0;
}

int c_file_write_all_atomic (const char* path, const void* data, size_t size)
{
    char*    temporaryPath;
    size_t   pathSize;
    uint32_t counter;
    int      descriptor;
    FILE*    stream;
    int      savedErrno;

    if (path == NULL || (data == NULL && size != 0)) {
        errno = EINVAL;
        return -1;
    }
    pathSize = strlen (path);
    if (pathSize > SIZE_MAX - 32) {
        errno = EOVERFLOW;
        return -1;
    }
    temporaryPath = (char*)c_malloc (pathSize + 32);
    if (temporaryPath == NULL) {
        return -1;
    }
    counter = c_internal_atomic_uint32_fetch_add (&gsFileTemporaryCounter, 1) + 1;
    if (snprintf (temporaryPath, pathSize + 32, "%s.clib-tmp-%u", path, counter) < 0) {
        c_free (temporaryPath);
        errno = EIO;
        return -1;
    }
#if defined(_WIN32)
    descriptor = _open (temporaryPath, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
#else
    descriptor = open (temporaryPath, O_WRONLY | O_CREAT | O_EXCL, 0600);
#endif
    if (descriptor < 0) {
        c_free (temporaryPath);
        return -1;
    }
#if defined(_WIN32)
    stream = _fdopen (descriptor, "wb");
#else
    stream = fdopen (descriptor, "wb");
#endif
    if (stream == NULL) {
#if defined(_WIN32)
        (void)_close (descriptor);
#else
        (void)close (descriptor);
#endif
        savedErrno = errno;
        (void)remove (temporaryPath);
        c_free (temporaryPath);
        errno = savedErrno;
        return -1;
    }
    if (size != 0 && fwrite (data, 1, size, stream) != size) {
        (void)fclose (stream);
        savedErrno = EIO;
        (void)remove (temporaryPath);
        c_free (temporaryPath);
        errno = savedErrno;
        return -1;
    }
    if (fclose (stream) != 0) {
        savedErrno = errno;
        (void)remove (temporaryPath);
        c_free (temporaryPath);
        errno = savedErrno;
        return -1;
    }
#if defined(_WIN32)
    if (!MoveFileExA (temporaryPath, path, MOVEFILE_REPLACE_EXISTING)) {
        savedErrno = EIO;
        (void)remove (temporaryPath);
        c_free (temporaryPath);
        errno = savedErrno;
        return -1;
    }
#else
    if (rename (temporaryPath, path) != 0) {
        savedErrno = errno;
        (void)remove (temporaryPath);
        c_free (temporaryPath);
        errno = savedErrno;
        return -1;
    }
#endif
    c_free (temporaryPath);
    return 0;
}

int c_file_size (const char* path, size_t* size)
{
    struct stat status;

    if (path == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (stat (path, &status) != 0) {
        return -1;
    }
    if (!S_ISREG (status.st_mode) || status.st_size < 0 || (uintmax_t)status.st_size > SIZE_MAX) {
        errno = EINVAL;
        return -1;
    }
    *size = (size_t)status.st_size;
    return 0;
}

int c_file_open_temp (char** path, int* fd)
{
    int savedErrno;

    if (path == NULL || fd == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    {
        char  temporaryPath[MAX_PATH];
        DWORD length;
        int   descriptor;

        length = GetTempPathA ((DWORD)sizeof (temporaryPath), temporaryPath);
        if (length == 0 || length >= (DWORD)sizeof (temporaryPath) ||
            GetTempFileNameA (temporaryPath, "clb", 0, temporaryPath) == 0) {
            errno = EIO;
            return -1;
        }
        descriptor = _open (temporaryPath, _O_RDWR | _O_BINARY);
        if (descriptor < 0) {
            savedErrno = errno;
            (void)remove (temporaryPath);
            errno = savedErrno;
            return -1;
        }
        *path = c_strdup (temporaryPath);
        if (*path == NULL) {
            (void)_close (descriptor);
            (void)remove (temporaryPath);
            return -1;
        }
        *fd = descriptor;
    }
#else
    {
        const char* temporaryDirectory = getenv ("TMPDIR");
        size_t      directorySize;
        char*       temporaryPath;
        int         descriptor;

        if (temporaryDirectory == NULL || temporaryDirectory[0] == '\0') {
            temporaryDirectory = "/tmp";
        }
        directorySize = strlen (temporaryDirectory);
        if (directorySize > SIZE_MAX - 14) {
            errno = EOVERFLOW;
            return -1;
        }
        temporaryPath = (char*)c_malloc (directorySize + 14);
        if (temporaryPath == NULL) {
            return -1;
        }
        memcpy (temporaryPath, temporaryDirectory, directorySize);
        if (directorySize != 0 && temporaryPath[directorySize - 1] != '/') {
            temporaryPath[directorySize++] = '/';
        }
        memcpy (temporaryPath + directorySize, "clib-XXXXXX", 12);
        temporaryPath[directorySize + 12] = '\0';
        descriptor = mkstemp (temporaryPath);
        if (descriptor < 0) {
            savedErrno = errno;
            c_free (temporaryPath);
            errno = savedErrno;
            return -1;
        }
        *fd = descriptor;
        *path = temporaryPath;
    }
#endif
    return 0;
}

int c_file_create_temp (char** path)
{
    char* temporaryPath;
    int   descriptor;
    int   savedErrno;

    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_file_open_temp (&temporaryPath, &descriptor) != 0) {
        return -1;
    }
#if defined(_WIN32)
    if (_close (descriptor) != 0) {
#else
    if (close (descriptor) != 0) {
#endif
        savedErrno = errno;
        (void)remove (temporaryPath);
        c_free (temporaryPath);
        errno = savedErrno;
        return -1;
    }
    *path = temporaryPath;
    return 0;
}

int c_file_open_temp_template (const char* templatePath, char** path, int* fd)
{
    char* temporaryPath;
    int   descriptor;
    int   savedErrno;

    if (templatePath == NULL || path == NULL || fd == NULL || strstr (templatePath, "XXXXXX") == NULL) {
        errno = EINVAL;
        return -1;
    }
    temporaryPath = c_strdup (templatePath);
    if (temporaryPath == NULL)
        return -1;
#if defined(_WIN32)
    if (_mktemp_s (temporaryPath, strlen (temporaryPath) + 1u) != 0) {
        c_free (temporaryPath);
        errno = EINVAL;
        return -1;
    }
    descriptor = _open (temporaryPath, _O_RDWR | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
#else
    descriptor = mkstemp (temporaryPath);
#endif
    if (descriptor < 0) {
        savedErrno = errno;
        c_free (temporaryPath);
        errno = savedErrno;
        return -1;
    }
    *path = temporaryPath;
    *fd = descriptor;
    return 0;
}

int c_file_create_temp_template (const char* templatePath, char** path)
{
    char* temporaryPath;
    int   descriptor;
    int   savedErrno;

    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_file_open_temp_template (templatePath, &temporaryPath, &descriptor) != 0)
        return -1;
#if defined(_WIN32)
    if (_close (descriptor) != 0) {
#else
    if (close (descriptor) != 0) {
#endif
        savedErrno = errno;
        (void)remove (temporaryPath);
        c_free (temporaryPath);
        errno = savedErrno;
        return -1;
    }
    *path = temporaryPath;
    return 0;
}

int c_mkstemp_full (char* templatePath, int flags, unsigned int mode)
{
    int descriptor;

    if (templatePath == NULL || strstr (templatePath, "XXXXXX") == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (_mktemp_s (templatePath, strlen (templatePath) + 1u) != 0) {
        errno = EINVAL;
        return -1;
    }
    descriptor = _open (templatePath, flags | _O_CREAT | _O_EXCL | _O_BINARY, (int)mode);
#else
    descriptor = mkstemp (templatePath);
    if (descriptor < 0)
        return -1;
    if (mode != 0600U && fchmod (descriptor, (mode_t)mode) != 0) {
        int savedErrno = errno;

        (void)close (descriptor);
        (void)remove (templatePath);
        errno = savedErrno;
        return -1;
    }
#if defined(F_SETFD) && defined(FD_CLOEXEC) && defined(O_CLOEXEC)
    if ((flags & O_CLOEXEC) != 0) {
        int descriptorFlags = fcntl (descriptor, F_GETFD);

        if (descriptorFlags < 0 || fcntl (descriptor, F_SETFD, descriptorFlags | FD_CLOEXEC) != 0) {
            int savedErrno = errno;

            (void)close (descriptor);
            (void)remove (templatePath);
            errno = savedErrno;
            return -1;
        }
    }
#endif
    (void)flags;
#endif
    return descriptor;
}

int c_mkstemp (char* templatePath)
{
    return c_mkstemp_full (templatePath, O_RDWR, 0600U);
}

int c_file_rename (const char* source, const char* destination)
{
    if (source == NULL || source[0] == '\0' || destination == NULL || destination[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (!MoveFileExA (source, destination, MOVEFILE_REPLACE_EXISTING)) {
        errno = EIO;
        return -1;
    }
    return 0;
#else
    return rename (source, destination);
#endif
}

int c_file_set_mode (const char* path, unsigned int mode)
{
    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _chmod (path, (mode & 0200U) != 0U ? _S_IREAD | _S_IWRITE : _S_IREAD);
#else
    return chmod (path, (mode_t)mode);
#endif
}

int c_file_get_mode (const char* path, unsigned int* mode)
{
#if defined(_WIN32)
    struct _stat status;

    if (path == NULL || path[0] == '\0' || mode == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (_stat (path, &status) != 0)
        return -1;
    *mode = (status.st_mode & _S_IREAD) != 0 ? 0400U : 0U;
    if ((status.st_mode & _S_IWRITE) != 0)
        *mode |= 0200U;
    return 0;
#else
    struct stat status;

    if (path == NULL || path[0] == '\0' || mode == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (stat (path, &status) != 0)
        return -1;
    *mode = (unsigned int)(status.st_mode & 07777U);
    return 0;
#endif
}

bool c_file_test (const char* path, CFileTest test)
{
    CFileType   type;
    struct stat status;

    if (path == NULL || test == 0 ||
        ((unsigned int)test & ~(unsigned int)(C_FILE_TEST_EXISTS | C_FILE_TEST_IS_REGULAR | C_FILE_TEST_IS_DIRECTORY |
                                              C_FILE_TEST_IS_SYMLINK | C_FILE_TEST_IS_EXECUTABLE)) != 0) {
        errno = EINVAL;
        return false;
    }
    if (c_file_query_type (path, false, &type) != 0)
        return false;
    if ((test & C_FILE_TEST_EXISTS) != 0)
        return true;
    if ((test & C_FILE_TEST_IS_REGULAR) != 0 && type != C_FILE_TYPE_REGULAR)
        return false;
    if ((test & C_FILE_TEST_IS_DIRECTORY) != 0 && type != C_FILE_TYPE_DIRECTORY)
        return false;
    if ((test & C_FILE_TEST_IS_SYMLINK) != 0 && type != C_FILE_TYPE_SYMLINK && type != C_FILE_TYPE_REPARSE)
        return false;
    if ((test & C_FILE_TEST_IS_EXECUTABLE) != 0) {
#if defined(_WIN32)
        (void)status;
        return type == C_FILE_TYPE_REGULAR;
#else
        if (stat (path, &status) != 0)
            return false;
        return (status.st_mode & S_IXUSR) != 0;
#endif
    }
    return true;
}

int c_file_get_contents (const char* path, void** data, size_t* size)
{
    return c_file_read_all (path, data, size);
}

int c_file_set_contents (const char* path, const void* data, size_t size)
{
    return c_file_write_all (path, data, size);
}

int c_file_set_contents_atomic (const char* path, const void* data, size_t size)
{
    return c_file_write_all_atomic (path, data, size);
}
