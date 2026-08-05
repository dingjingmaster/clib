#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): expose POSIX symlink declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include <clib/file.h>
#include <clib/stdio.h>

#include <assert.h>
#include <clib/memory.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#if !defined(_WIN32)
#include <unistd.h>
#endif

int main (void)
{
    assert (c_file_error_quark () != C_QUARK_INVALID);
    assert (c_file_error_from_errno (ENOENT) == C_FILE_ERROR_NOT_FOUND &&
            c_file_error_from_errno (EACCES) == C_FILE_ERROR_PERMISSION_DENIED &&
            c_file_error_from_errno (EINVAL) == C_FILE_ERROR_FAILED);
    const char* path = "clib-test-file.bin";
    const char* renamedPath = "clib-test-file-renamed.bin";
#if !defined(_WIN32)
    const char* linkPath = "clib-test-file-link";
    const char* longLinkPath = "clib-test-file-long-link";
    char*       linkTarget = NULL;
    char        longTargetInput[300];
    char*       longTarget = NULL;
#endif
    char*        temporaryPath = NULL;
    char*        openedTemporaryPath = NULL;
    const char   expected[] = "clib-file";
    const char   replacement[] = "clib-write";
    const char   atomic[] = "clib-atomic";
    FILE*        stream;
    void*        data = NULL;
    size_t       size;
    unsigned int mode;
    char         sentinel;
    struct stat  status;
    CFileType    type;
    int          temporaryFd;
    int          mkstempFlags = O_RDWR;
    char         mkstempTemplate[] = "clib-mkstemp-XXXXXX";
    char         mkstempFullTemplate[] = "clib-mkstemp-full-XXXXXX";

#if defined(O_CLOEXEC)
    mkstempFlags |= O_CLOEXEC;
#endif

    errno = 0;
    if (c_file_read_all (NULL, &data, &size) != -1 || errno != EINVAL) {
        return 1;
    }
    data = (void*)&sentinel;
    size = 23;
    errno = 0;
    if (c_file_read_all (".", &data, &size) != -1 || errno != EINVAL || data != (void*)&sentinel || size != 23) {
        return 52;
    }
    stream = fopen (path, "wb");
    if (stream == NULL || fwrite (expected, 1, sizeof (expected) - 1, stream) != sizeof (expected) - 1 ||
        fclose (stream) != 0) {
        if (stream != NULL) {
            fclose (stream);
        }
        remove (path);
        return 2;
    }
    if (c_file_read_all (path, &data, &size) != 0 || size != sizeof (expected) - 1 ||
        memcmp (data, expected, size) != 0) {
        c_free (data);
        remove (path);
        return 3;
    }
    c_free (data);
    size = 23;
    errno = 0;
    if (c_file_read_all (path, NULL, &size) != -1 || errno != EINVAL || size != 23) {
        remove (path);
        return 34;
    }
    errno = 0;
    if (c_file_size (path, NULL) != -1 || errno != EINVAL) {
        remove (path);
        return 35;
    }
    errno = 0;
    if (c_file_query_type (path, true, NULL) != -1 || errno != EINVAL) {
        remove (path);
        return 36;
    }
    errno = 0;
    if (c_file_get_mode (path, NULL) != -1 || errno != EINVAL) {
        remove (path);
        return 37;
    }
    if (c_file_size (path, &size) != 0 || size != sizeof (expected) - 1) {
        remove (path);
        return 4;
    }
    if (c_file_query_type (path, true, &type) != 0 || type != C_FILE_TYPE_REGULAR ||
        c_file_query_type (path, false, &type) != 0 || type != C_FILE_TYPE_REGULAR) {
        remove (path);
        return 22;
    }
#if !defined(_WIN32)
    if (symlink (path, linkPath) != 0 || c_file_query_type (linkPath, false, &type) != 0 ||
        type != C_FILE_TYPE_SYMLINK || c_file_query_type (linkPath, true, &type) != 0 || type != C_FILE_TYPE_REGULAR) {
        remove (linkPath);
        remove (path);
        return 24;
    }
    errno = 0;
    if (c_file_read_link (linkPath, NULL) != -1 || errno != EINVAL) {
        remove (linkPath);
        remove (path);
        return 38;
    }
    if (c_file_read_link (linkPath, &linkTarget) != 0 || strcmp (linkTarget, path) != 0) {
        c_free (linkTarget);
        remove (linkPath);
        remove (path);
        return 25;
    }
    c_free (linkTarget);
    linkTarget = &sentinel;
    errno = 0;
    if (c_file_read_link (NULL, &linkTarget) != -1 || errno != EINVAL || linkTarget != &sentinel) {
        remove (linkPath);
        remove (path);
        return 51;
    }
    errno = 0;
    if (c_file_read_link (path, &linkTarget) != -1 || errno != EINVAL || linkTarget != &sentinel) {
        remove (linkPath);
        remove (path);
        return 26;
    }
    for (size_t index = 0; index + 1 < sizeof (longTargetInput); index++) {
        longTargetInput[index] = 'x';
    }
    longTargetInput[sizeof (longTargetInput) - 1] = '\0';
    if (symlink (longTargetInput, longLinkPath) != 0 || c_file_read_link (longLinkPath, &longTarget) != 0 ||
        strcmp (longTarget, longTargetInput) != 0) {
        c_free (longTarget);
        remove (longLinkPath);
        remove (linkPath);
        remove (path);
        return 27;
    }
    c_free (longTarget);
    remove (longLinkPath);
    remove (linkPath);
#endif
    type = C_FILE_TYPE_SPECIAL;
    errno = 0;
    if (c_file_query_type (NULL, true, &type) != -1 || errno != EINVAL || type != C_FILE_TYPE_SPECIAL) {
        remove (path);
        return 23;
    }
    type = C_FILE_TYPE_SPECIAL;
    errno = 0;
    if (c_file_query_type ("clib-no-such-file", true, &type) != -1 || errno == 0 || type != C_FILE_TYPE_SPECIAL) {
        remove (path);
        return 31;
    }
    if (c_file_write_all (path, replacement, sizeof (replacement) - 1) != 0 ||
        c_file_read_all (path, &data, &size) != 0 || size != sizeof (replacement) - 1 ||
        memcmp (data, replacement, size) != 0) {
        c_free (data);
        remove (path);
        return 5;
    }
    c_free (data);
    data = NULL;
    if (c_file_write_all (path, NULL, 0) != 0 || c_file_size (path, &size) != 0 || size != 0) {
        remove (path);
        return 6;
    }
    errno = 0;
    if (c_file_write_all (path, NULL, 1) != -1 || errno != EINVAL) {
        remove (path);
        return 7;
    }
    if (c_file_write_all_atomic (path, atomic, sizeof (atomic) - 1) != 0 || c_file_read_all (path, &data, &size) != 0 ||
        size != sizeof (atomic) - 1 || memcmp (data, atomic, size) != 0) {
        c_free (data);
        remove (path);
        return 8;
    }
    c_free (data);
    data = NULL;
    errno = 0;
    if (c_file_write_all_atomic (path, NULL, 1) != -1 || errno != EINVAL || c_file_read_all (path, &data, &size) != 0 ||
        size != sizeof (atomic) - 1 || memcmp (data, atomic, size) != 0) {
        c_free (data);
        remove (path);
        return 47;
    }
    c_free (data);
    data = NULL;
    if (c_file_write_all_atomic (path, NULL, 0) != 0 || c_file_size (path, &size) != 0 || size != 0) {
        remove (path);
        return 9;
    }
    remove (path);

    if (c_file_create_temp (&temporaryPath) != 0 || temporaryPath == NULL || c_file_size (temporaryPath, &size) != 0 ||
        size != 0) {
        remove (temporaryPath);
        c_free (temporaryPath);
        return 15;
    }
    if (c_file_read_all (temporaryPath, &data, &size) != 0 || size != 0) {
        remove (temporaryPath);
        c_free (data);
        c_free (temporaryPath);
        return 16;
    }
    c_free (data);
    if (remove (temporaryPath) != 0) {
        c_free (temporaryPath);
        return 17;
    }
    c_free (temporaryPath);
    if (c_file_open_temp (&openedTemporaryPath, &temporaryFd) != 0 || openedTemporaryPath == NULL ||
        temporaryFd < 0) {
        remove (openedTemporaryPath);
        c_free (openedTemporaryPath);
        return 53;
    }
    if (c_stdio_close (temporaryFd) != 0 || c_file_size (openedTemporaryPath, &size) != 0 || size != 0) {
        remove (openedTemporaryPath);
        c_free (openedTemporaryPath);
        return 54;
    }
    remove (openedTemporaryPath);
    c_free (openedTemporaryPath);
    if (c_file_open_temp_template ("clib-template-open-XXXXXX", &openedTemporaryPath, &temporaryFd) != 0 ||
        openedTemporaryPath == NULL || temporaryFd < 0 || strstr (openedTemporaryPath, "XXXXXX") != NULL) {
        remove (openedTemporaryPath);
        c_free (openedTemporaryPath);
        return 55;
    }
    if (c_stdio_close (temporaryFd) != 0 || c_file_size (openedTemporaryPath, &size) != 0 || size != 0) {
        remove (openedTemporaryPath);
        c_free (openedTemporaryPath);
        return 56;
    }
    remove (openedTemporaryPath);
    c_free (openedTemporaryPath);
    if (c_file_create_temp_template ("clib-template-create-XXXXXX", &temporaryPath) != 0 ||
        temporaryPath == NULL || strstr (temporaryPath, "XXXXXX") != NULL || c_file_size (temporaryPath, &size) != 0 ||
        size != 0) {
        remove (temporaryPath);
        c_free (temporaryPath);
        return 57;
    }
    remove (temporaryPath);
    c_free (temporaryPath);
    errno = 0;
    if (c_file_open_temp_template ("missing-placeholder", &openedTemporaryPath, &temporaryFd) != -1 ||
        errno != EINVAL) {
        return 58;
    }
    temporaryFd = c_mkstemp (mkstempTemplate);
    if (temporaryFd < 0 || strstr (mkstempTemplate, "XXXXXX") != NULL) {
        if (temporaryFd >= 0)
            c_stdio_close (temporaryFd);
        remove (mkstempTemplate);
        return 59;
    }
    if (c_stdio_close (temporaryFd) != 0 || c_file_size (mkstempTemplate, &size) != 0 || size != 0) {
        remove (mkstempTemplate);
        return 60;
    }
    remove (mkstempTemplate);
    temporaryFd = c_mkstemp_full (mkstempFullTemplate, mkstempFlags, 0600U);
    if (temporaryFd < 0 || strstr (mkstempFullTemplate, "XXXXXX") != NULL) {
        if (temporaryFd >= 0)
            c_stdio_close (temporaryFd);
        remove (mkstempFullTemplate);
        return 61;
    }
    if (c_stdio_close (temporaryFd) != 0 || c_file_get_mode (mkstempFullTemplate, &mode) != 0) {
        remove (mkstempFullTemplate);
        return 62;
    }
#if !defined(_WIN32)
    if ((mode & 0777U) != 0600U) {
        remove (mkstempFullTemplate);
        return 63;
    }
#endif
    remove (mkstempFullTemplate);
    errno = 0;
    if (c_mkstemp (NULL) != -1 || errno != EINVAL) {
        return 64;
    }
    temporaryPath = &sentinel;
    errno = 0;
    if (c_file_create_temp (NULL) != -1 || errno != EINVAL || temporaryPath != &sentinel) {
        return 18;
    }
    if (c_file_write_all (path, expected, sizeof (expected) - 1) != 0 || c_file_rename (path, renamedPath) != 0 ||
        c_file_read_all (renamedPath, &data, &size) != 0 || size != sizeof (expected) - 1 ||
        memcmp (data, expected, size) != 0) {
        c_free (data);
        remove (path);
        remove (renamedPath);
        return 19;
    }
    c_free (data);
    remove (renamedPath);
    errno = 0;
    if (c_file_rename (NULL, renamedPath) != -1 || errno != EINVAL) {
        return 20;
    }
    if (c_file_write_all (path, expected, sizeof (expected) - 1) != 0) {
        return 48;
    }
    errno = 0;
    if (c_file_rename (path, NULL) != -1 || errno != EINVAL || c_file_read_all (path, &data, &size) != 0 ||
        size != sizeof (expected) - 1 || memcmp (data, expected, size) != 0) {
        c_free (data);
        remove (path);
        return 49;
    }
    c_free (data);
    data = NULL;
    remove (path);
    if (c_file_write_all (renamedPath, expected, sizeof (expected) - 1) != 0 ||
        c_file_set_mode (renamedPath, 0600U) != 0 || c_file_get_mode (renamedPath, &mode) != 0 ||
        stat (renamedPath, &status) != 0) {
        remove (renamedPath);
        return 21;
    }
#if defined(_WIN32)
    if ((mode & 0600U) != 0600U) {
#else
    if (mode != (unsigned int)(status.st_mode & 07777U)) {
#endif
        remove (renamedPath);
        return 28;
    }
    mode = 0123U;
    errno = 0;
    if (c_file_set_mode (NULL, 0600U) != -1 || errno != EINVAL) {
        remove (renamedPath);
        return 50;
    }
    errno = 0;
    if (c_file_get_mode (NULL, &mode) != -1 || errno != EINVAL || mode != 0123U) {
        remove (renamedPath);
        return 29;
    }
    size = 23;
    errno = 0;
    if (c_file_size ("clib-no-such-file", &size) != -1 || errno == 0 || size != 23) {
        remove (renamedPath);
        return 32;
    }
    mode = 0123U;
    errno = 0;
    if (c_file_get_mode ("clib-no-such-file", &mode) != -1 || errno == 0 || mode != 0123U) {
        remove (renamedPath);
        return 33;
    }
    data = (void*)&sentinel;
    size = 23;
    errno = 0;
    if (c_file_read_all ("clib-no-such-file", &data, &size) != -1 || errno == 0 || data != (void*)&sentinel ||
        size != 23) {
        remove (renamedPath);
        return 30;
    }
    remove (renamedPath);
    return 0;
}
