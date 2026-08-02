#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX process declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "process.h"

#include <clib/memory.h>

#include <errno.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

struct _CProcess
{
    bool waited;
#if defined(_WIN32)
    HANDLE handle;
#else
    pid_t pid;
#endif
};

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
                                           const char* const* envp)
{
    CProcess* process;

    if (executable == NULL || executable[0] == '\0' || argv == NULL || argc == 0 || argv[argc] != NULL) {
        errno = EINVAL;
        return NULL;
    }
#if defined(_WIN32)
    {
        STARTUPINFOA        startup = {0};
        PROCESS_INFORMATION information = {0};
        char*               command;
        char*               environment = NULL;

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
        startup.cb = sizeof (startup);
        if (!CreateProcessA (executable, command, NULL, NULL, FALSE, 0, environment, NULL, &startup, &information)) {
            c_free (command);
            c_free (environment);
            errno = EIO;
            return NULL;
        }
        CloseHandle (information.hThread);
        c_free (command);
        c_free (environment);
        process = (CProcess*)c_malloc (sizeof (*process));
        if (process == NULL) {
            CloseHandle (information.hProcess);
            return NULL;
        }
        process->waited = false;
        process->handle = information.hProcess;
        return process;
    }
#else
    {
        pid_t pid = fork ();

        if (pid < 0) {
            return NULL;
        }
        if (pid == 0) {
            (void)argc;
            if (envp == NULL) {
                execvp (executable, (char* const*)argv);
            } else {
                execve (executable, (char* const*)argv, (char* const*)envp);
            }
            _exit (127);
        }
        process = (CProcess*)c_malloc (sizeof (*process));
        if (process == NULL) {
            (void)waitpid (pid, NULL, 0);
            return NULL;
        }
        process->waited = false;
        process->pid = pid;
        return process;
    }
#endif
}

CProcess* c_process_spawn (const char* executable, const char* const* argv, size_t argc)
{
    return c_process_spawn_internal (executable, argv, argc, NULL);
}

CProcess* c_process_spawn_with_environment (const char* executable, const char* const* argv, size_t argc,
                                            const char* const* envp)
{
    return c_process_spawn_internal (executable, argv, argc, envp);
}

int c_process_wait (CProcess* process, int* exitCode)
{
    if (process == NULL || exitCode == NULL || process->waited) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (WaitForSingleObject (process->handle, INFINITE) != WAIT_OBJECT_0 ||
        !GetExitCodeProcess (process->handle, (DWORD*)exitCode)) {
        errno = EIO;
        return -1;
    }
#else
    {
        int status;

        if (waitpid (process->pid, &status, 0) < 0) {
            return -1;
        }
        if (WIFEXITED (status)) {
            *exitCode = WEXITSTATUS (status);
        } else if (WIFSIGNALED (status)) {
            *exitCode = 128 + WTERMSIG (status);
        } else {
            *exitCode = 1;
        }
    }
#endif
    process->waited = true;
    return 0;
}

int c_process_wait_timeout (CProcess* process, uint32_t timeoutMs, int* exitCode)
{
    if (process == NULL || exitCode == NULL || process->waited) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    {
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

        for (elapsed = 0; elapsed <= timeoutMs; ++elapsed) {
            int   status;
            pid_t result = waitpid (process->pid, &status, WNOHANG);

            if (result == process->pid) {
                if (WIFEXITED (status)) {
                    *exitCode = WEXITSTATUS (status);
                } else if (WIFSIGNALED (status)) {
                    *exitCode = 128 + WTERMSIG (status);
                } else {
                    *exitCode = 1;
                }
                process->waited = true;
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
    process->waited = true;
    return 0;
}

int c_process_terminate (CProcess* process)
{
    if (process == NULL || process->waited) {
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

bool c_process_free (CProcess* process)
{
    if (process == NULL) {
        return true;
    }
    if (!process->waited) {
        errno = EBUSY;
        return false;
    }
#if defined(_WIN32)
    CloseHandle (process->handle);
#endif
    c_free (process);
    return true;
}
