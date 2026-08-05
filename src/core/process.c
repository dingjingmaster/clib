#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX process declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "process.h"

#include "internal/portability/atomic.h"
#include "internal/portability/wait.h"

#include <clib/memory.h>
#include <clib/quark.h>
#include <clib/shell.h>
#include <clib/string-util.h>
#include <clib/string-view.h>
#include <clib/thread.h>
#include <clib/time.h>

#include <errno.h>
#include <limits.h>
#include <string.h>

#if !defined(_WIN32)
static int c_process_status_to_exit_code (int status);
#endif

CQuark c_spawn_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-spawn-error-quark");
    return quark;
}

CQuark c_spawn_exit_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-spawn-exit-error-quark");
    return quark;
}

CSpawnError c_spawn_error_from_errno (int errorNumber)
{
    switch (errorNumber) {
    case ECHILD:
    case EAGAIN:
        return C_SPAWN_ERROR_FORK;
    case EACCES:
        return C_SPAWN_ERROR_ACCES;
    case ENOEXEC:
        return C_SPAWN_ERROR_NOEXEC;
    case ENOENT:
        return C_SPAWN_ERROR_NOT_FOUND;
    case EIO:
        return C_SPAWN_ERROR_READ;
    default:
        return C_SPAWN_ERROR_FAILED;
    }
}

int c_spawn_check_wait_status (int waitStatus, int* exitCode)
{
    if (exitCode == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (waitStatus < 0) {
        errno = ECHILD;
        return -1;
    }
#if defined(_WIN32)
    *exitCode = waitStatus;
#else
    *exitCode = c_process_status_to_exit_code (waitStatus);
#endif
    return 0;
}
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <poll.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

static int c_process_deadline (uint32_t timeoutMs, int64_t* deadline)
{
    int64_t now;

    if (c_time_monotonic_us (&now) != 0) {
        return -1;
    }
    *deadline = now + (int64_t)timeoutMs * 1000;
    return 0;
}

static int c_process_remaining_ms (int64_t deadline, int* remainingMs)
{
    int64_t now;
    int64_t remaining;

    if (c_time_monotonic_us (&now) != 0) {
        return -1;
    }
    remaining = deadline - now;
    if (remaining <= 0) {
        *remainingMs = 0;
    } else if (remaining / 1000 >= INT_MAX) {
        *remainingMs = INT_MAX;
    } else {
        *remainingMs = (int)((remaining + 999) / 1000);
    }
    return 0;
}

#if defined(_WIN32)
static int c_process_read_handle_timeout (HANDLE handle, void* data, size_t size, size_t* transferred,
                                          uint32_t timeoutMs)
{
    int64_t deadline;

    if (handle == NULL || size > UINT32_MAX) {
        errno = handle == NULL ? EINVAL : EOVERFLOW;
        return -1;
    }
    if (size == 0) {
        *transferred = 0;
        return 0;
    }
    if (c_process_deadline (timeoutMs, &deadline) != 0) {
        return -1;
    }
    for (;;) {
        DWORD available;
        DWORD result;
        int   remainingMs;

        if (PeekNamedPipe (handle, NULL, 0, NULL, &available, NULL)) {
            if (available != 0 && ReadFile (handle, data, (DWORD)size, &result, NULL)) {
                *transferred = result;
                return 0;
            }
        } else if (GetLastError () == ERROR_BROKEN_PIPE) {
            *transferred = 0;
            return 0;
        } else {
            errno = EIO;
            return -1;
        }
        if (c_process_remaining_ms (deadline, &remainingMs) != 0) {
            return -1;
        }
        if (remainingMs == 0) {
            errno = ETIMEDOUT;
            return -1;
        }
        Sleep (remainingMs > 1 ? 1 : (DWORD)remainingMs);
    }
}
#else
static int c_process_read_fd_timeout (int fd, void* data, size_t size, size_t* transferred, uint32_t timeoutMs)
{
    int64_t deadline;

    if (fd < 0) {
        errno = EINVAL;
        return -1;
    }
    if (size == 0) {
        *transferred = 0;
        return 0;
    }
    if (c_process_deadline (timeoutMs, &deadline) != 0) {
        return -1;
    }
    for (;;) {
        struct pollfd descriptor = {fd, POLLIN, 0};
        int           remainingMs;
        int           result;
        ssize_t       readResult;

        if (c_process_remaining_ms (deadline, &remainingMs) != 0) {
            return -1;
        }
        result = poll (&descriptor, 1, remainingMs);
        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (result == 0) {
            errno = ETIMEDOUT;
            return -1;
        }
        if ((descriptor.revents & (POLLIN | POLLHUP)) == 0) {
            errno = EIO;
            return -1;
        }
        readResult = read (fd, data, size);
        if (readResult < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        *transferred = (size_t)readResult;
        return 0;
    }
}
#endif

struct _CProcess
{
    CInternalAtomicUint32 waited;
    CInternalAtomicUint32 observedExit;
    int                   observedExitCode;
    CInternalMutex        pipeMutex;
    CInternalMutex        waitMutex;
    CInternalCondition    waitCondition;
    bool                  sharedWaitActive;
#if defined(_WIN32)
    HANDLE handle;
    HANDLE stdinHandle;
    HANDLE stdoutHandle;
    HANDLE stderrHandle;
#else
    pid_t pid;
    int   stdinFd;
    int   stdoutFd;
    int   stderrFd;
#endif
};

struct _CProcessOwner
{
    CProcess* process;
    CThread*  reaper;
    bool      processGroup;
};

static void c_process_owner_reap (void* userData)
{
    CProcessOwner* owner = (CProcessOwner*)userData;
    int            exitCode;

    (void)c_process_wait_shared (owner->process, &exitCode);
}

#if !defined(_WIN32)
static int c_process_status_to_exit_code (int status)
{
    if (WIFEXITED (status))
        return WEXITSTATUS (status);
    if (WIFSIGNALED (status))
        return 128 + WTERMSIG (status);
    return 1;
}
#endif

#if defined(_WIN32)
static char* c_process_command_line (const char* executable, const char* const* argv, size_t argc)
{
    size_t index;
    size_t length = 3;
    char*  command;
    char*  cursor;

    for (index = 0; index < argc; ++index) {
        if (argv[index] == NULL) {
            errno = EINVAL;
            return NULL;
        }
        length += strlen (argv[index]) + 3;
    }
    command = (char*)c_malloc (length + strlen (executable));
    if (command == NULL) {
        return NULL;
    }
    cursor = command;
    *cursor++ = '"';
    memcpy (cursor, executable, strlen (executable));
    cursor += strlen (executable);
    *cursor++ = '"';
    for (index = 0; index < argc; ++index) {
        size_t argumentSize = strlen (argv[index]);

        *cursor++ = ' ';
        *cursor++ = '"';
        memcpy (cursor, argv[index], argumentSize);
        cursor += argumentSize;
        *cursor++ = '"';
    }
    *cursor = '\0';
    return command;
}
#endif

static CProcess* c_process_spawn_internal (const char* executable, const char* const* argv, size_t argc,
                                           const char* const* envp, const char* workingDirectory, bool searchPath,
                                           bool withPipes, bool processGroup, int childStdinFd, int childStdoutFd,
                                           int childStderrFd)
{
    CProcess* process;

    if (executable == NULL || executable[0] == '\0' || argv == NULL || argc == 0 || argv[argc] != NULL) {
        errno = EINVAL;
        return NULL;
    }
#if defined(_WIN32)
    {
        (void)processGroup;
        (void)searchPath;
        if (childStdinFd >= 0 || childStdoutFd >= 0 || childStderrFd >= 0) {
            errno = ENOTSUP;
            return NULL;
        }
        STARTUPINFOA        startup = {0};
        PROCESS_INFORMATION information = {0};
        SECURITY_ATTRIBUTES security = {0};
        char*               command;
        char*               environment = NULL;
        HANDLE              childStdin = NULL;
        HANDLE              childStdout = NULL;
        HANDLE              childStderr = NULL;
        HANDLE              stdinHandle = NULL;
        HANDLE              stdoutHandle = NULL;
        HANDLE              stderrHandle = NULL;

        command = c_process_command_line (executable, argv, argc);
        if (command == NULL) {
            return NULL;
        }
        if (envp != NULL) {
            size_t index;
            size_t length = 2;
            char*  cursor;

            for (index = 0; envp[index] != NULL; ++index) {
                size_t size = strlen (envp[index]);

                if (size > SIZE_MAX - length - 1) {
                    c_free (command);
                    errno = EOVERFLOW;
                    return NULL;
                }
                length += size + 1;
            }
            environment = (char*)c_malloc (length);
            if (environment == NULL) {
                c_free (command);
                return NULL;
            }
            cursor = environment;
            for (index = 0; envp[index] != NULL; ++index) {
                size_t size = strlen (envp[index]);

                memcpy (cursor, envp[index], size);
                cursor += size;
                *cursor++ = '\0';
            }
            *cursor = '\0';
        }
        if (withPipes) {
            security.nLength = sizeof (security);
            security.bInheritHandle = TRUE;
            if (!CreatePipe (&childStdin, &stdinHandle, &security, 0) ||
                !CreatePipe (&stdoutHandle, &childStdout, &security, 0) ||
                !CreatePipe (&stderrHandle, &childStderr, &security, 0) ||
                !SetHandleInformation (stdinHandle, HANDLE_FLAG_INHERIT, 0) ||
                !SetHandleInformation (stdoutHandle, HANDLE_FLAG_INHERIT, 0) ||
                !SetHandleInformation (stderrHandle, HANDLE_FLAG_INHERIT, 0)) {
                CloseHandle (childStdin);
                CloseHandle (childStdout);
                CloseHandle (childStderr);
                CloseHandle (stdinHandle);
                CloseHandle (stdoutHandle);
                CloseHandle (stderrHandle);
                c_free (command);
                c_free (environment);
                errno = EIO;
                return NULL;
            }
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdInput = childStdin;
            startup.hStdOutput = childStdout;
            startup.hStdError = childStderr;
        }
        startup.cb = sizeof (startup);
        if (!CreateProcessA (executable, command, NULL, NULL, withPipes ? TRUE : FALSE, 0, environment,
                             workingDirectory, &startup, &information)) {
            c_free (command);
            c_free (environment);
            CloseHandle (childStdin);
            CloseHandle (childStdout);
            CloseHandle (childStderr);
            CloseHandle (stdinHandle);
            CloseHandle (stdoutHandle);
            CloseHandle (stderrHandle);
            errno = EIO;
            return NULL;
        }
        CloseHandle (information.hThread);
        CloseHandle (childStdin);
        CloseHandle (childStdout);
        CloseHandle (childStderr);
        c_free (command);
        c_free (environment);
        process = (CProcess*)c_malloc (sizeof (*process));
        if (process == NULL) {
            CloseHandle (information.hProcess);
            CloseHandle (stdinHandle);
            CloseHandle (stdoutHandle);
            CloseHandle (stderrHandle);
            return NULL;
        }
        if (!c_internal_mutex_init (&process->pipeMutex)) {
            CloseHandle (information.hProcess);
            CloseHandle (stdinHandle);
            CloseHandle (stdoutHandle);
            CloseHandle (stderrHandle);
            c_free (process);
            errno = EAGAIN;
            return NULL;
        }
        if (!c_internal_mutex_init (&process->waitMutex)) {
            c_internal_mutex_destroy (&process->pipeMutex);
            CloseHandle (information.hProcess);
            CloseHandle (stdinHandle);
            CloseHandle (stdoutHandle);
            CloseHandle (stderrHandle);
            c_free (process);
            errno = EAGAIN;
            return NULL;
        }
        if (!c_internal_condition_init (&process->waitCondition)) {
            c_internal_mutex_destroy (&process->waitMutex);
            c_internal_mutex_destroy (&process->pipeMutex);
            CloseHandle (information.hProcess);
            CloseHandle (stdinHandle);
            CloseHandle (stdoutHandle);
            CloseHandle (stderrHandle);
            c_free (process);
            errno = EAGAIN;
            return NULL;
        }
        c_internal_atomic_uint32_init (&process->waited, 0);
        c_internal_atomic_uint32_init (&process->observedExit, 0);
        process->observedExitCode = 0;
        process->sharedWaitActive = false;
        process->handle = information.hProcess;
        process->stdinHandle = stdinHandle;
        process->stdoutHandle = stdoutHandle;
        process->stderrHandle = stderrHandle;
        return process;
    }
#else
    {
        int   stdinPipe[2] = {-1, -1};
        int   stdoutPipe[2] = {-1, -1};
        int   stderrPipe[2] = {-1, -1};
        pid_t pid;

        if (withPipes && (pipe (stdinPipe) != 0 || pipe (stdoutPipe) != 0 || pipe (stderrPipe) != 0)) {
            if (stdinPipe[0] >= 0) {
                close (stdinPipe[0]);
                close (stdinPipe[1]);
            }
            if (stdoutPipe[0] >= 0) {
                close (stdoutPipe[0]);
                close (stdoutPipe[1]);
            }
            if (stderrPipe[0] >= 0) {
                close (stderrPipe[0]);
                close (stderrPipe[1]);
            }
            return NULL;
        }
        pid = fork ();

        if (pid < 0) {
            if (withPipes) {
                close (stdinPipe[0]);
                close (stdinPipe[1]);
                close (stdoutPipe[0]);
                close (stdoutPipe[1]);
                close (stderrPipe[0]);
                close (stderrPipe[1]);
            }
            return NULL;
        }
        if (pid == 0) {
            (void)argc;
            if (processGroup && setpgid (0, 0) != 0)
                _exit (127);
            if (workingDirectory != NULL && chdir (workingDirectory) != 0)
                _exit (127);
            if (childStdinFd >= 0 && dup2 (childStdinFd, STDIN_FILENO) < 0)
                _exit (127);
            if (childStdoutFd >= 0 && dup2 (childStdoutFd, STDOUT_FILENO) < 0)
                _exit (127);
            if (childStderrFd >= 0 && dup2 (childStderrFd, STDERR_FILENO) < 0)
                _exit (127);
            if (childStdinFd > STDERR_FILENO)
                close (childStdinFd);
            if (childStdoutFd > STDERR_FILENO && childStdoutFd != childStdinFd)
                close (childStdoutFd);
            if (childStderrFd > STDERR_FILENO && childStderrFd != childStdinFd && childStderrFd != childStdoutFd)
                close (childStderrFd);
            if (withPipes) {
                (void)dup2 (stdinPipe[0], STDIN_FILENO);
                (void)dup2 (stdoutPipe[1], STDOUT_FILENO);
                (void)dup2 (stderrPipe[1], STDERR_FILENO);
                close (stdinPipe[0]);
                close (stdinPipe[1]);
                close (stdoutPipe[0]);
                close (stdoutPipe[1]);
                close (stderrPipe[0]);
                close (stderrPipe[1]);
            }
            if (searchPath || envp == NULL) {
                execvp (executable, (char* const*)argv);
            } else {
                execve (executable, (char* const*)argv, (char* const*)envp);
            }
            _exit (127);
        }
        if (withPipes) {
            close (stdinPipe[0]);
            close (stdoutPipe[1]);
            close (stderrPipe[1]);
        }
        if (processGroup && setpgid (pid, pid) != 0 && errno != ESRCH) {
            (void)kill (pid, SIGTERM);
            (void)waitpid (pid, NULL, 0);
            errno = EIO;
            return NULL;
        }
        process = (CProcess*)c_malloc (sizeof (*process));
        if (process == NULL) {
            if (withPipes) {
                close (stdinPipe[1]);
                close (stdoutPipe[0]);
                close (stderrPipe[0]);
            }
            (void)waitpid (pid, NULL, 0);
            return NULL;
        }
        if (!c_internal_mutex_init (&process->pipeMutex)) {
            if (withPipes) {
                close (stdinPipe[1]);
                close (stdoutPipe[0]);
                close (stderrPipe[0]);
            }
            (void)waitpid (pid, NULL, 0);
            c_free (process);
            errno = EAGAIN;
            return NULL;
        }
        if (!c_internal_mutex_init (&process->waitMutex)) {
            c_internal_mutex_destroy (&process->pipeMutex);
            if (withPipes) {
                close (stdinPipe[1]);
                close (stdoutPipe[0]);
                close (stderrPipe[0]);
            }
            (void)waitpid (pid, NULL, 0);
            c_free (process);
            errno = EAGAIN;
            return NULL;
        }
        if (!c_internal_condition_init (&process->waitCondition)) {
            c_internal_mutex_destroy (&process->waitMutex);
            c_internal_mutex_destroy (&process->pipeMutex);
            if (withPipes) {
                close (stdinPipe[1]);
                close (stdoutPipe[0]);
                close (stderrPipe[0]);
            }
            (void)waitpid (pid, NULL, 0);
            c_free (process);
            errno = EAGAIN;
            return NULL;
        }
        c_internal_atomic_uint32_init (&process->waited, 0);
        c_internal_atomic_uint32_init (&process->observedExit, 0);
        process->observedExitCode = 0;
        process->sharedWaitActive = false;
        process->pid = pid;
        process->stdinFd = stdinPipe[1];
        process->stdoutFd = stdoutPipe[0];
        process->stderrFd = stderrPipe[0];
        return process;
    }
#endif
}

CProcess* c_process_spawn (const char* executable, const char* const* argv, size_t argc)
{
    return c_process_spawn_internal (executable, argv, argc, NULL, NULL, false, false, false, -1, -1, -1);
}

CProcess* c_process_spawn_with_environment (const char* executable, const char* const* argv, size_t argc,
                                            const char* const* envp)
{
    return c_process_spawn_internal (executable, argv, argc, envp, NULL, false, false, false, -1, -1, -1);
}

CProcess* c_process_spawn_with_directory (const char* executable, const char* const* argv, size_t argc,
                                          const char* const* envp, const char* workingDirectory)
{
    if (workingDirectory != NULL && workingDirectory[0] == '\0') {
        errno = EINVAL;
        return NULL;
    }
    return c_process_spawn_internal (executable, argv, argc, envp, workingDirectory, false, false, false, -1, -1, -1);
}

CProcess* c_process_spawn_search_path (const char* executable, const char* const* argv, size_t argc,
                                       const char* const* envp)
{
    return c_process_spawn_internal (executable, argv, argc, envp, NULL, true, false, false, -1, -1, -1);
}

CProcess* c_process_spawn_with_pipes (const char* executable, const char* const* argv, size_t argc,
                                      const char* const* envp)
{
    return c_process_spawn_internal (executable, argv, argc, envp, NULL, false, true, false, -1, -1, -1);
}

CProcess* c_process_spawn_with_pipes_directory (const char* executable, const char* const* argv, size_t argc,
                                                const char* const* envp, const char* workingDirectory)
{
    if (workingDirectory != NULL && workingDirectory[0] == '\0') {
        errno = EINVAL;
        return NULL;
    }
    return c_process_spawn_internal (executable, argv, argc, envp, workingDirectory, false, true, false, -1, -1, -1);
}

CProcess* c_process_spawn_search_path_with_pipes (const char* executable, const char* const* argv, size_t argc,
                                                  const char* const* envp)
{
    return c_process_spawn_internal (executable, argv, argc, envp, NULL, true, true, false, -1, -1, -1);
}

CProcess* c_spawn_async_with_pipes (const char* workingDirectory, const char* executable, const char* const* argv,
                                    size_t argc, const char* const* envp)
{
    if (workingDirectory != NULL && workingDirectory[0] == '\0') {
        errno = EINVAL;
        return NULL;
    }
    return c_process_spawn_internal (executable, argv, argc, envp, workingDirectory, false, true, false, -1, -1, -1);
}

CProcess* c_spawn_async_with_fds (const char* workingDirectory, const char* executable, const char* const* argv,
                                  size_t argc, const char* const* envp, int stdinFd, int stdoutFd, int stderrFd)
{
    if (workingDirectory != NULL && workingDirectory[0] == '\0') {
        errno = EINVAL;
        return NULL;
    }
    return c_process_spawn_internal (executable, argv, argc, envp, workingDirectory, false, false, false, stdinFd,
                                     stdoutFd, stderrFd);
}

#if defined(_WIN32)
typedef int (*CProcessReadFunc) (CProcess* process, void* data, size_t size, size_t* transferred, uint32_t timeoutMs);
static int c_process_read_all (CProcess* process, CProcessReadFunc readFunc, char** data, size_t* size)
{
    char*  buffer = NULL;
    size_t length = 0;
    size_t capacity = 0;

    for (;;) {
        char   chunk[256];
        size_t transferred = 0;

        if (readFunc (process, chunk, sizeof (chunk), &transferred, 1000) != 0) {
            c_free (buffer);
            return -1;
        }
        if (transferred == 0)
            break;
        if (length > SIZE_MAX - transferred - 1) {
            c_free (buffer);
            errno = EOVERFLOW;
            return -1;
        }
        if (length + transferred + 1 > capacity) {
            size_t newCapacity = capacity == 0 ? 256 : capacity;
            char*  resized;

            while (newCapacity < length + transferred + 1) {
                if (newCapacity > SIZE_MAX / 2) {
                    c_free (buffer);
                    errno = EOVERFLOW;
                    return -1;
                }
                newCapacity *= 2;
            }
            resized = (char*)c_realloc (buffer, newCapacity);
            if (resized == NULL) {
                c_free (buffer);
                return -1;
            }
            buffer = resized;
            capacity = newCapacity;
        }
        memcpy (buffer + length, chunk, transferred);
        length += transferred;
    }
    if (buffer == NULL) {
        buffer = (char*)c_malloc (1);
        if (buffer == NULL)
            return -1;
    }
    buffer[length] = '\0';
    *data = buffer;
    *size = length;
    return 0;
}
#endif

static int c_process_append_bytes (char** data, size_t* size, size_t* capacity, const char* chunk, size_t chunkSize)
{
    if (chunkSize == 0)
        return 0;
    if (*size > SIZE_MAX - chunkSize - 1) {
        errno = EOVERFLOW;
        return -1;
    }
    if (*size + chunkSize + 1 > *capacity) {
        size_t newCapacity = *capacity == 0 ? 256 : *capacity;
        char*  resized;

        while (newCapacity < *size + chunkSize + 1) {
            if (newCapacity > SIZE_MAX / 2) {
                errno = EOVERFLOW;
                return -1;
            }
            newCapacity *= 2;
        }
        resized = (char*)c_realloc (*data, newCapacity);
        if (resized == NULL)
            return -1;
        *data = resized;
        *capacity = newCapacity;
    }
    memcpy (*data + *size, chunk, chunkSize);
    *size += chunkSize;
    (*data)[*size] = '\0';
    return 0;
}

static int c_process_ensure_empty_buffer (char** data, size_t* size)
{
    if (*data == NULL) {
        *data = (char*)c_malloc (1);
        if (*data == NULL)
            return -1;
        (*data)[0] = '\0';
        *size = 0;
    }
    return 0;
}

#if !defined(_WIN32)
static int c_process_read_all_pipes (CProcess* process, char** stdoutData, size_t* stdoutSize, char** stderrData,
                                     size_t* stderrSize)
{
    char*  output = NULL;
    char*  errorOutput = NULL;
    size_t outputSize = 0;
    size_t errorSize = 0;
    size_t outputCapacity = 0;
    size_t errorCapacity = 0;
    bool   stdoutOpen;
    bool   stderrOpen;

    if (process == NULL || stdoutData == NULL || stdoutSize == NULL || stderrData == NULL || stderrSize == NULL) {
        errno = EINVAL;
        return -1;
    }
    (void)c_process_close_stdin (process);
    stdoutOpen = process->stdoutFd >= 0;
    stderrOpen = process->stderrFd >= 0;
    while (stdoutOpen || stderrOpen) {
        struct pollfd fds[2];
        nfds_t        count = 0;
        int           result;
        nfds_t        index;

        if (stdoutOpen) {
            fds[count].fd = process->stdoutFd;
            fds[count].events = POLLIN;
            fds[count].revents = 0;
            ++count;
        }
        if (stderrOpen) {
            fds[count].fd = process->stderrFd;
            fds[count].events = POLLIN;
            fds[count].revents = 0;
            ++count;
        }
        result = poll (fds, count, -1);
        if (result < 0) {
            if (errno == EINTR)
                continue;
            c_free (output);
            c_free (errorOutput);
            return -1;
        }
        for (index = 0; index < count; ++index) {
            char    chunk[4096];
            ssize_t transferred;
            bool    isStdout = fds[index].fd == process->stdoutFd;

            if ((fds[index].revents & (POLLIN | POLLHUP | POLLERR)) == 0)
                continue;
            transferred = read (fds[index].fd, chunk, sizeof (chunk));
            if (transferred < 0) {
                if (errno == EINTR)
                    continue;
                c_free (output);
                c_free (errorOutput);
                return -1;
            }
            if (transferred == 0) {
                if (isStdout) {
                    stdoutOpen = false;
                    (void)c_process_close_stdout (process);
                } else {
                    stderrOpen = false;
                    (void)c_process_close_stderr (process);
                }
                continue;
            }
            if (isStdout) {
                if (c_process_append_bytes (&output, &outputSize, &outputCapacity, chunk, (size_t)transferred) != 0) {
                    c_free (output);
                    c_free (errorOutput);
                    return -1;
                }
            } else if (c_process_append_bytes (&errorOutput, &errorSize, &errorCapacity, chunk,
                                               (size_t)transferred) != 0) {
                c_free (output);
                c_free (errorOutput);
                return -1;
            }
        }
    }
    if (c_process_ensure_empty_buffer (&output, &outputSize) != 0 ||
        c_process_ensure_empty_buffer (&errorOutput, &errorSize) != 0) {
        c_free (output);
        c_free (errorOutput);
        return -1;
    }
    *stdoutData = output;
    *stdoutSize = outputSize;
    *stderrData = errorOutput;
    *stderrSize = errorSize;
    return 0;
}
#endif

int c_spawn_sync (const char* workingDirectory, const char* executable, const char* const* argv, size_t argc,
                  const char* const* envp, char** stdoutData, size_t* stdoutSize, char** stderrData,
                  size_t* stderrSize, int* exitCode)
{
    CProcess* process;
    char*     output = NULL;
    char*     errorOutput = NULL;
    size_t    outputSize = 0;
    size_t    errorSize = 0;
    int       childExit = 0;
    int       savedErrno;

    if ((stdoutData != NULL && *stdoutData != NULL) || (stderrData != NULL && *stderrData != NULL)) {
        errno = EINVAL;
        return -1;
    }
    process = c_process_spawn_with_pipes_directory (executable, argv, argc, envp, workingDirectory);
    if (process == NULL)
        return -1;
#if defined(_WIN32)
    if (c_process_read_all (process, c_process_read_stdout_timeout, &output, &outputSize) != 0 ||
        c_process_read_all (process, c_process_read_stderr_timeout, &errorOutput, &errorSize) != 0)
#else
    if (c_process_read_all_pipes (process, &output, &outputSize, &errorOutput, &errorSize) != 0)
#endif
    {
        savedErrno = errno;
        c_free (output);
        c_free (errorOutput);
        (void)c_process_terminate (process);
        (void)c_process_free (process);
        errno = savedErrno;
        return -1;
    }
    if (c_process_wait (process, &childExit) != 0) {
        savedErrno = errno;
        c_free (output);
        c_free (errorOutput);
        (void)c_process_terminate (process);
        (void)c_process_free (process);
        errno = savedErrno;
        return -1;
    }
    if (!c_process_free (process)) {
        savedErrno = errno;
        c_free (output);
        c_free (errorOutput);
        errno = savedErrno;
        return -1;
    }
    if (stdoutData != NULL)
        *stdoutData = output;
    else
        c_free (output);
    if (stdoutSize != NULL)
        *stdoutSize = outputSize;
    if (stderrData != NULL)
        *stderrData = errorOutput;
    else
        c_free (errorOutput);
    if (stderrSize != NULL)
        *stderrSize = errorSize;
    if (exitCode != NULL)
        *exitCode = childExit;
    return 0;
}

int c_spawn_command_line_sync (const char* commandLine, int* exitCode)
{
    char** argv = NULL;
    size_t argc = 0;
    int    result;

    if (commandLine == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_shell_parse_argv (c_string_view_from_cstr (commandLine), &argv, &argc) != 0)
        return -1;
    result = c_spawn_sync (NULL, argv[0], (const char* const*)argv, argc, NULL, NULL, NULL, NULL, NULL, exitCode);
    c_strv_free (argv, argc);
    return result;
}

CProcess* c_spawn_command_line_async (const char* commandLine)
{
    char**    argv = NULL;
    size_t    argc = 0;
    CProcess* process;

    if (commandLine == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_shell_parse_argv (c_string_view_from_cstr (commandLine), &argv, &argc) != 0)
        return NULL;
    process = c_process_spawn (argv[0], (const char* const*)argv, argc);
    c_strv_free (argv, argc);
    return process;
}

static CProcessOwner* c_process_owner_spawn_internal (const char* executable, const char* const* argv, size_t argc,
                                                      const char* const* envp, const char* workingDirectory,
                                                      bool processGroup)
{
    CProcessOwner* owner;
    CProcess*      process;
    int            savedErrno;

    if (workingDirectory != NULL && workingDirectory[0] == '\0') {
        errno = EINVAL;
        return NULL;
    }
    process = c_process_spawn_internal (executable, argv, argc, envp, workingDirectory, false, false, processGroup, -1, -1, -1);
    if (process == NULL) {
        return NULL;
    }
    owner = (CProcessOwner*)c_malloc (sizeof (*owner));
    if (owner == NULL) {
        savedErrno = errno;
        (void)c_process_terminate (process);
        (void)c_process_wait_shared (process, &(int){0});
        (void)c_process_free (process);
        errno = savedErrno;
        return NULL;
    }
    owner->process = process;
    owner->processGroup = processGroup;
    owner->reaper = c_thread_new (c_process_owner_reap, owner);
    if (owner->reaper == NULL) {
        savedErrno = errno;
        (void)c_process_terminate (process);
        (void)c_process_wait_shared (process, &(int){0});
        (void)c_process_free (process);
        c_free (owner);
        errno = savedErrno;
        return NULL;
    }
    return owner;
}

CProcessOwner* c_process_owner_spawn (const char* executable, const char* const* argv, size_t argc,
                                      const char* const* envp, const char* workingDirectory)
{
    return c_process_owner_spawn_internal (executable, argv, argc, envp, workingDirectory, false);
}

CProcessOwner* c_process_owner_spawn_group (const char* executable, const char* const* argv, size_t argc,
                                            const char* const* envp, const char* workingDirectory)
{
#if defined(_WIN32)
    (void)executable;
    (void)argv;
    (void)argc;
    (void)envp;
    (void)workingDirectory;
    errno = ENOTSUP;
    return NULL;
#else
    return c_process_owner_spawn_internal (executable, argv, argc, envp, workingDirectory, true);
#endif
}

int c_process_owner_wait (CProcessOwner* owner, int* exitCode)
{
    if (owner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_process_wait_shared (owner->process, exitCode);
}

int c_process_owner_wait_timeout (CProcessOwner* owner, uint32_t timeoutMs, int* exitCode)
{
    if (owner == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_process_wait_shared_timeout (owner->process, timeoutMs, exitCode);
}

int c_process_owner_terminate (CProcessOwner* owner)
{
    if (owner == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (owner->processGroup) {
        errno = ENOTSUP;
        return -1;
    }
#else
    if (owner->processGroup) {
        if (kill (-owner->process->pid, SIGTERM) != 0) {
            return -1;
        }
        return 0;
    }
#endif
    return c_process_terminate (owner->process);
}

bool c_process_owner_free (CProcessOwner* owner)
{
    int  exitCode;
    bool result;

    if (owner == NULL) {
        return true;
    }
    (void)c_process_owner_terminate (owner);
    if (c_process_wait_shared (owner->process, &exitCode) != 0) {
        return false;
    }
    if (!c_thread_join (owner->reaper)) {
        return false;
    }
    result = c_thread_free (owner->reaper);
    if (!c_process_free (owner->process)) {
        result = false;
    }
    c_free (owner);
    return result;
}

int c_process_write_stdin (CProcess* process, const void* data, size_t size, size_t* transferred)
{
    if (process == NULL || (data == NULL && size != 0) || transferred == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&process->pipeMutex);
#if defined(_WIN32)
    {
        DWORD result;

        if (process->stdinHandle == NULL || size > UINT32_MAX ||
            !WriteFile (process->stdinHandle, data, (DWORD)size, &result, NULL)) {
            c_internal_mutex_unlock (&process->pipeMutex);
            errno = EIO;
            return -1;
        }
        *transferred = result;
    }
#else
    {
        ssize_t result;

        if (process->stdinFd < 0) {
            c_internal_mutex_unlock (&process->pipeMutex);
            errno = EINVAL;
            return -1;
        }
        result = write (process->stdinFd, data, size);
        if (result < 0) {
            c_internal_mutex_unlock (&process->pipeMutex);
            return -1;
        }
        *transferred = (size_t)result;
    }
#endif
    c_internal_mutex_unlock (&process->pipeMutex);
    return 0;
}

int c_process_read_stdout (CProcess* process, void* data, size_t size, size_t* transferred)
{
    if (process == NULL || (data == NULL && size != 0) || transferred == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&process->pipeMutex);
#if defined(_WIN32)
    {
        DWORD result;

        if (process->stdoutHandle == NULL || size > UINT32_MAX ||
            !ReadFile (process->stdoutHandle, data, (DWORD)size, &result, NULL)) {
            c_internal_mutex_unlock (&process->pipeMutex);
            errno = EIO;
            return -1;
        }
        *transferred = result;
    }
#else
    {
        ssize_t result;

        if (process->stdoutFd < 0) {
            c_internal_mutex_unlock (&process->pipeMutex);
            errno = EINVAL;
            return -1;
        }
        result = read (process->stdoutFd, data, size);
        if (result < 0) {
            c_internal_mutex_unlock (&process->pipeMutex);
            return -1;
        }
        *transferred = (size_t)result;
    }
#endif
    c_internal_mutex_unlock (&process->pipeMutex);
    return 0;
}

int c_process_read_stderr (CProcess* process, void* data, size_t size, size_t* transferred)
{
    if (process == NULL || (data == NULL && size != 0) || transferred == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&process->pipeMutex);
#if defined(_WIN32)
    {
        DWORD result;

        if (process->stderrHandle == NULL || size > UINT32_MAX ||
            !ReadFile (process->stderrHandle, data, (DWORD)size, &result, NULL)) {
            c_internal_mutex_unlock (&process->pipeMutex);
            errno = EIO;
            return -1;
        }
        *transferred = result;
    }
#else
    {
        ssize_t result;

        if (process->stderrFd < 0) {
            c_internal_mutex_unlock (&process->pipeMutex);
            errno = EINVAL;
            return -1;
        }
        result = read (process->stderrFd, data, size);
        if (result < 0) {
            c_internal_mutex_unlock (&process->pipeMutex);
            return -1;
        }
        *transferred = (size_t)result;
    }
#endif
    c_internal_mutex_unlock (&process->pipeMutex);
    return 0;
}

// cppcheck-suppress constParameterPointer
int c_process_read_stdout_timeout (CProcess* process, void* data, size_t size, size_t* transferred, uint32_t timeoutMs)
{
    if (process == NULL || (data == NULL && size != 0) || transferred == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&process->pipeMutex);
#if defined(_WIN32)
    {
        int result = c_process_read_handle_timeout (process->stdoutHandle, data, size, transferred, timeoutMs);
        c_internal_mutex_unlock (&process->pipeMutex);
        return result;
    }
#else
    {
        int result = c_process_read_fd_timeout (process->stdoutFd, data, size, transferred, timeoutMs);
        c_internal_mutex_unlock (&process->pipeMutex);
        return result;
    }
#endif
}

// cppcheck-suppress constParameterPointer
int c_process_read_stderr_timeout (CProcess* process, void* data, size_t size, size_t* transferred, uint32_t timeoutMs)
{
    if (process == NULL || (data == NULL && size != 0) || transferred == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&process->pipeMutex);
#if defined(_WIN32)
    {
        int result = c_process_read_handle_timeout (process->stderrHandle, data, size, transferred, timeoutMs);
        c_internal_mutex_unlock (&process->pipeMutex);
        return result;
    }
#else
    {
        int result = c_process_read_fd_timeout (process->stderrFd, data, size, transferred, timeoutMs);
        c_internal_mutex_unlock (&process->pipeMutex);
        return result;
    }
#endif
}

bool c_process_close_stdin (CProcess* process)
{
    if (process == NULL) {
        return true;
    }
    c_internal_mutex_lock (&process->pipeMutex);
#if defined(_WIN32)
    if (process->stdinHandle == NULL) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return true;
    }
    if (!CloseHandle (process->stdinHandle)) {
        c_internal_mutex_unlock (&process->pipeMutex);
        errno = EIO;
        return false;
    }
    process->stdinHandle = NULL;
#else
    if (process->stdinFd < 0) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return true;
    }
    if (close (process->stdinFd) != 0) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return false;
    }
    process->stdinFd = -1;
#endif
    c_internal_mutex_unlock (&process->pipeMutex);
    return true;
}

bool c_process_close_stdout (CProcess* process)
{
    if (process == NULL) {
        return true;
    }
    c_internal_mutex_lock (&process->pipeMutex);
#if defined(_WIN32)
    if (process->stdoutHandle == NULL) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return true;
    }
    if (!CloseHandle (process->stdoutHandle)) {
        c_internal_mutex_unlock (&process->pipeMutex);
        errno = EIO;
        return false;
    }
    process->stdoutHandle = NULL;
#else
    if (process->stdoutFd < 0) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return true;
    }
    if (close (process->stdoutFd) != 0) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return false;
    }
    process->stdoutFd = -1;
#endif
    c_internal_mutex_unlock (&process->pipeMutex);
    return true;
}

bool c_process_close_stderr (CProcess* process)
{
    if (process == NULL) {
        return true;
    }
    c_internal_mutex_lock (&process->pipeMutex);
#if defined(_WIN32)
    if (process->stderrHandle == NULL) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return true;
    }
    if (!CloseHandle (process->stderrHandle)) {
        c_internal_mutex_unlock (&process->pipeMutex);
        errno = EIO;
        return false;
    }
    process->stderrHandle = NULL;
#else
    if (process->stderrFd < 0) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return true;
    }
    if (close (process->stderrFd) != 0) {
        c_internal_mutex_unlock (&process->pipeMutex);
        return false;
    }
    process->stderrFd = -1;
#endif
    c_internal_mutex_unlock (&process->pipeMutex);
    return true;
}

int c_process_wait (CProcess* process, int* exitCode)
{
    if (process == NULL || exitCode == NULL || c_internal_atomic_uint32_load (&process->waited) != 0) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (c_internal_atomic_uint32_load (&process->observedExit) != 0) {
        *exitCode = process->observedExitCode;
    } else if (WaitForSingleObject (process->handle, INFINITE) != WAIT_OBJECT_0 ||
               !GetExitCodeProcess (process->handle, (DWORD*)exitCode)) {
        errno = EIO;
        return -1;
    }
#else
    {
        int status;

        if (c_internal_atomic_uint32_load (&process->observedExit) != 0) {
            *exitCode = process->observedExitCode;
        } else {
            if (waitpid (process->pid, &status, 0) < 0) {
                return -1;
            }
            *exitCode = c_process_status_to_exit_code (status);
        }
    }
#endif
    c_internal_atomic_uint32_store (&process->waited, 1);
    return 0;
}

int c_process_wait_timeout (CProcess* process, uint32_t timeoutMs, int* exitCode)
{
    if (process == NULL || exitCode == NULL || c_internal_atomic_uint32_load (&process->waited) != 0) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    {
        if (c_internal_atomic_uint32_load (&process->observedExit) != 0) {
            *exitCode = process->observedExitCode;
            c_internal_atomic_uint32_store (&process->waited, 1);
            return 0;
        }
        DWORD result = WaitForSingleObject (process->handle, timeoutMs);

        if (result == WAIT_TIMEOUT) {
            errno = ETIMEDOUT;
            return -1;
        }
        if (result != WAIT_OBJECT_0 || !GetExitCodeProcess (process->handle, (DWORD*)exitCode)) {
            errno = EIO;
            return -1;
        }
    }
#else
    {
        struct timespec delay = {0, 1000000};
        uint32_t        elapsed;

        if (c_internal_atomic_uint32_load (&process->observedExit) != 0) {
            *exitCode = process->observedExitCode;
            c_internal_atomic_uint32_store (&process->waited, 1);
            return 0;
        }

        for (elapsed = 0; elapsed <= timeoutMs; ++elapsed) {
            int   status;
            pid_t result = waitpid (process->pid, &status, WNOHANG);

            if (result == process->pid) {
                *exitCode = c_process_status_to_exit_code (status);
                process->observedExitCode = *exitCode;
                c_internal_atomic_uint32_store (&process->waited, 1);
                return 0;
            }
            if (result < 0) {
                return -1;
            }
            if (elapsed == timeoutMs) {
                break;
            }
            (void)nanosleep (&delay, NULL);
        }
        errno = ETIMEDOUT;
        return -1;
    }
#endif
    c_internal_atomic_uint32_store (&process->waited, 1);
    return 0;
}

int c_process_wait_shared (CProcess* process, int* exitCode)
{
    int result = 0;

    if (process == NULL || exitCode == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_internal_mutex_lock (&process->waitMutex);
    if (c_internal_atomic_uint32_load (&process->waited) != 0 &&
        c_internal_atomic_uint32_load (&process->observedExit) == 0) {
        c_internal_mutex_unlock (&process->waitMutex);
        errno = EINVAL;
        return -1;
    }
    while (c_internal_atomic_uint32_load (&process->waited) == 0) {
        if (!process->sharedWaitActive) {
            int savedErrno;

            process->sharedWaitActive = true;
            c_internal_mutex_unlock (&process->waitMutex);
#if defined(_WIN32)
            {
                DWORD waitResult;

                waitResult = WaitForSingleObject (process->handle, INFINITE);
                if (waitResult != WAIT_OBJECT_0 || !GetExitCodeProcess (process->handle, (DWORD*)exitCode)) {
                    errno = EIO;
                    result = -1;
                }
            }
#else
            {
                int   status;
                pid_t waitResult;

                do {
                    waitResult = waitpid (process->pid, &status, 0);
                } while (waitResult < 0 && errno == EINTR);
                if (waitResult != process->pid) {
                    result = -1;
                } else {
                    *exitCode = c_process_status_to_exit_code (status);
                }
            }
#endif
            savedErrno = errno;
            c_internal_mutex_lock (&process->waitMutex);
            process->sharedWaitActive = false;
            if (result == 0) {
                process->observedExitCode = *exitCode;
                c_internal_atomic_uint32_store (&process->observedExit, 1);
                c_internal_atomic_uint32_store (&process->waited, 1);
            }
            c_internal_condition_notify_all (&process->waitCondition);
            c_internal_mutex_unlock (&process->waitMutex);
            if (result != 0) {
                errno = savedErrno;
            }
            return result;
        }
        c_internal_condition_wait (&process->waitCondition, &process->waitMutex);
    }
    *exitCode = process->observedExitCode;
    c_internal_mutex_unlock (&process->waitMutex);
    return 0;
}

int c_process_wait_shared_timeout (CProcess* process, uint32_t timeoutMs, int* exitCode)
{
    int64_t deadline;

    if (process == NULL || exitCode == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_process_deadline (timeoutMs, &deadline) != 0) {
        return -1;
    }
    c_internal_mutex_lock (&process->waitMutex);
    if (c_internal_atomic_uint32_load (&process->waited) != 0 &&
        c_internal_atomic_uint32_load (&process->observedExit) == 0) {
        c_internal_mutex_unlock (&process->waitMutex);
        errno = EINVAL;
        return -1;
    }
    while (c_internal_atomic_uint32_load (&process->waited) == 0) {
        int remainingMs;

        if (c_process_remaining_ms (deadline, &remainingMs) != 0) {
            c_internal_mutex_unlock (&process->waitMutex);
            return -1;
        }
        if (!process->sharedWaitActive) {
            int result = 0;
            int savedErrno;

            process->sharedWaitActive = true;
            c_internal_mutex_unlock (&process->waitMutex);
#if defined(_WIN32)
            {
                DWORD waitResult = WaitForSingleObject (process->handle, (DWORD)remainingMs);

                if (waitResult == WAIT_TIMEOUT) {
                    errno = ETIMEDOUT;
                    result = -1;
                } else if (waitResult != WAIT_OBJECT_0 || !GetExitCodeProcess (process->handle, (DWORD*)exitCode)) {
                    errno = EIO;
                    result = -1;
                }
            }
#else
            {
                int   status;
                pid_t waitResult;

                for (;;) {
                    waitResult = waitpid (process->pid, &status, WNOHANG);
                    if (waitResult == process->pid)
                        break;
                    if (waitResult < 0) {
                        if (errno == EINTR)
                            continue;
                        result = -1;
                        break;
                    }
                    if (c_process_remaining_ms (deadline, &remainingMs) != 0) {
                        result = -1;
                        break;
                    }
                    if (remainingMs == 0) {
                        errno = ETIMEDOUT;
                        result = -1;
                        break;
                    }
                    {
                        struct timespec delay = {0, 1000000};

                        (void)nanosleep (&delay, NULL);
                    }
                }
                if (waitResult == process->pid && result == 0) {
                    *exitCode = c_process_status_to_exit_code (status);
                } else if (result == 0) {
                    errno = ETIMEDOUT;
                    result = -1;
                }
            }
#endif
            savedErrno = errno;
            c_internal_mutex_lock (&process->waitMutex);
            process->sharedWaitActive = false;
            if (result == 0) {
                process->observedExitCode = *exitCode;
                c_internal_atomic_uint32_store (&process->observedExit, 1);
                c_internal_atomic_uint32_store (&process->waited, 1);
            }
            c_internal_condition_notify_all (&process->waitCondition);
            c_internal_mutex_unlock (&process->waitMutex);
            if (result != 0)
                errno = savedErrno;
            return result;
        }
        if (remainingMs == 0) {
            c_internal_mutex_unlock (&process->waitMutex);
            errno = ETIMEDOUT;
            return -1;
        }
        if (c_internal_condition_wait_timeout (&process->waitCondition, &process->waitMutex, (uint32_t)remainingMs) <
            0) {
            c_internal_mutex_unlock (&process->waitMutex);
            errno = EIO;
            return -1;
        }
    }
    *exitCode = process->observedExitCode;
    c_internal_mutex_unlock (&process->waitMutex);
    return 0;
}

int c_process_terminate (CProcess* process)
{
    if (process == NULL || c_internal_atomic_uint32_load (&process->waited) != 0) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (!TerminateProcess (process->handle, 1)) {
        errno = EIO;
        return -1;
    }
#else
    if (kill (process->pid, SIGTERM) != 0) {
        return -1;
    }
#endif
    return 0;
}

bool c_process_is_running (CProcess* process)
{
    if (process == NULL) {
        errno = EINVAL;
        return false;
    }
    if (c_internal_atomic_uint32_load (&process->waited) != 0 ||
        c_internal_atomic_uint32_load (&process->observedExit) != 0)
        return false;
#if defined(_WIN32)
    {
        DWORD result = WaitForSingleObject (process->handle, 0);

        if (result == WAIT_TIMEOUT)
            return true;
        if (result != WAIT_OBJECT_0 || !GetExitCodeProcess (process->handle, (DWORD*)&process->observedExitCode)) {
            errno = EIO;
            return false;
        }
        c_internal_atomic_uint32_store (&process->observedExit, 1);
        return false;
    }
#else
    {
        int   status;
        pid_t result = waitpid (process->pid, &status, WNOHANG);

        if (result == 0)
            return true;
        if (result < 0)
            return false;
        process->observedExitCode = c_process_status_to_exit_code (status);
        c_internal_atomic_uint32_store (&process->observedExit, 1);
        return false;
    }
#endif
}

bool c_process_free (CProcess* process)
{
    if (process == NULL) {
        return true;
    }
    if (c_internal_atomic_uint32_load (&process->waited) == 0) {
        errno = EBUSY;
        return false;
    }
#if defined(_WIN32)
    {
        bool result = c_process_close_stdin (process);

        if (!c_process_close_stdout (process)) {
            result = false;
        }
        if (!c_process_close_stderr (process)) {
            result = false;
        }

        CloseHandle (process->handle);
        c_internal_condition_destroy (&process->waitCondition);
        c_internal_mutex_destroy (&process->waitMutex);
        c_internal_mutex_destroy (&process->pipeMutex);
        c_free (process);
        return result;
    }
#else
    {
        bool result = c_process_close_stdin (process);

        if (!c_process_close_stdout (process)) {
            result = false;
        }
        if (!c_process_close_stderr (process)) {
            result = false;
        }

        c_internal_mutex_destroy (&process->pipeMutex);
        c_internal_condition_destroy (&process->waitCondition);
        c_internal_mutex_destroy (&process->waitMutex);
        c_free (process);
        return result;
    }
#endif
}
