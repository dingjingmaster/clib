#include <clib/process-lock.h>

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#if !defined(_WIN32)
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

int main (int argc, char* argv[])
{
    const char*   path = "clib-test-process-lock.lock";
    CProcessLock* first;
    CProcessLock* third;
    FILE*         stream;
    long          pid = 0;

#if !defined(_WIN32)
    if (argc == 3 && strcmp (argv[1], "--try-lock") == 0) {
        CProcessLock* lock;

        errno = 0;
        lock = c_process_lock_acquire (argv[2]);
        if (lock == NULL && (errno == EACCES || errno == EAGAIN)) {
            return 0;
        }
        c_process_lock_release (lock);
        return 10;
    }
#else
    (void)argc;
    (void)argv;
#endif

    remove (path);

    errno = 0;
    assert (c_process_lock_acquire (NULL) == NULL);
    assert (errno == EINVAL);
    assert (!c_process_lock_is_acquired (NULL));
    assert (c_process_lock_get_fd (NULL) == -1);
    assert (c_process_lock_get_path (NULL) == NULL);
    c_process_lock_release (NULL);

    first = c_process_lock_acquire (path);
#if defined(_WIN32)
    assert (first == NULL);
    assert (errno == ENOTSUP);
    remove (path);
    return 0;
#else
    pid_t         child;
    int           status;

    assert (first != NULL);
    assert (c_process_lock_is_acquired (first));
    assert (c_process_lock_get_fd (first) >= 0);
    assert (c_process_lock_get_path (first) != NULL);

    stream = fopen (path, "rb");
    assert (stream != NULL);
    assert (fscanf (stream, "%ld", &pid) == 1);
    assert (pid == (long)getpid ());
    fclose (stream);

    child = fork ();
    assert (child >= 0);
    if (child == 0) {
        execl (argv[0], argv[0], "--try-lock", path, (char*)NULL);
        _Exit (20);
    }
    assert (waitpid (child, &status, 0) == child);
    assert (WIFEXITED (status));
    assert (WEXITSTATUS (status) == 0);

    c_process_lock_release (first);

    third = c_process_lock_acquire (path);
    assert (third != NULL);
    c_process_lock_release (third);
    remove (path);

    return 0;
#endif
}
