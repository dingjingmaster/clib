#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX file lock declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "process-lock.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/types.h>
#include <unistd.h>
#endif

struct _CProcessLock
{
    char* path;
    int   fd;
    bool  acquired;
};

static char* c_process_lock_strdup (const char* value)
{
    size_t length;
    char*  copy;

    length = strlen (value) + 1U;
    copy = c_malloc (length);
    if (copy == NULL) {
        return NULL;
    }
    memcpy (copy, value, length);
    return copy;
}

CProcessLock* c_process_lock_acquire (const char* path)
{
#if defined(_WIN32)
    (void)path;
    errno = ENOTSUP;
    return NULL;
#else
    CProcessLock* lock;
    char          pidBuffer[64];
    int           savedErrno;
    int           pidSize;
    int           fd;

    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return NULL;
    }

    fd = open (path, O_CREAT | O_RDWR
#if defined(O_CLOEXEC)
                         | O_CLOEXEC
#endif
               ,
               0644);
    if (fd < 0) {
        return NULL;
    }
#if !defined(O_CLOEXEC) && defined(FD_CLOEXEC)
    (void)fcntl (fd, F_SETFD, FD_CLOEXEC);
#endif

    if (flock (fd, LOCK_EX | LOCK_NB) != 0) {
        savedErrno = errno;
        close (fd);
        errno = savedErrno;
        return NULL;
    }

    lock = c_malloc0 (sizeof (*lock));
    if (lock == NULL) {
        savedErrno = errno;
        close (fd);
        errno = savedErrno;
        return NULL;
    }

    lock->path = c_process_lock_strdup (path);
    if (lock->path == NULL) {
        savedErrno = errno;
        c_free (lock);
        close (fd);
        errno = savedErrno;
        return NULL;
    }

    pidSize = snprintf (pidBuffer, sizeof (pidBuffer), "%ld\n", (long)getpid ());
    if (pidSize > 0) {
        (void)ftruncate (fd, 0);
        (void)lseek (fd, 0, SEEK_SET);
        (void)write (fd, pidBuffer, (size_t)pidSize);
    }

    lock->fd = fd;
    lock->acquired = true;
    return lock;
#endif
}

bool c_process_lock_is_acquired (const CProcessLock* lock)
{
    return lock != NULL && lock->acquired;
}

int c_process_lock_get_fd (const CProcessLock* lock)
{
    if (lock == NULL || !lock->acquired) {
        return -1;
    }
    return lock->fd;
}

const char* c_process_lock_get_path (const CProcessLock* lock)
{
    if (lock == NULL) {
        return NULL;
    }
    return lock->path;
}

void c_process_lock_release (CProcessLock* lock)
{
#if defined(_WIN32)
    if (lock == NULL) {
        return;
    }
    c_free (lock->path);
    c_free (lock);
#else
    if (lock == NULL) {
        return;
    }
    if (lock->fd >= 0) {
        (void)flock (lock->fd, LOCK_UN);
        (void)close (lock->fd);
    }

    c_free (lock->path);
    c_free (lock);
#endif
}
