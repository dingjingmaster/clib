#include <clib/process.h>

#include <errno.h>

int main (void)
{
    int       exitCode;
    CProcess* process;
#if defined(_WIN32)
    const char* executable = "cmd.exe";
    const char* arguments[] = {"cmd.exe", "/C", "exit", "7", NULL};
#else
    const char* executable = "/bin/sh";
    const char* arguments[] = {"sh", "-c", "exit 7", NULL};
#endif
#if defined(_WIN32)
    const char* terminateArguments[] = {"cmd.exe", "/C", "timeout", "/T", "10", "/NOBREAK", NULL};
#else
    const char* terminateArguments[] = {"sh", "-c", "sleep 10", NULL};
#endif

    process = c_process_spawn (executable, arguments, sizeof (arguments) / sizeof (arguments[0]) - 1);
    if (process == NULL || c_process_free (process)) {
        c_process_free (process);
        return 1;
    }
    if (c_process_wait (process, &exitCode) != 0 || exitCode != 7 || !c_process_free (process)) {
        c_process_free (process);
        return 2;
    }
    process = c_process_spawn (executable, terminateArguments,
                               sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1);
    if (process == NULL) {
        return 3;
    }
    errno = 0;
    if (c_process_wait_timeout (process, 1, &exitCode) != -1 || errno != ETIMEDOUT ||
        c_process_terminate (process) != 0 || c_process_wait (process, &exitCode) != 0 || !c_process_free (process)) {
        c_process_free (process);
        return 4;
    }
    errno = 0;
    if (c_process_wait (NULL, &exitCode) != -1 || errno != EINVAL) {
        return 5;
    }
    process = c_process_spawn (executable, terminateArguments,
                               sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1);
    if (process == NULL || c_process_terminate (process) != 0 || c_process_wait (process, &exitCode) != 0 ||
        !c_process_free (process)) {
        c_process_free (process);
        return 6;
    }
    return 0;
}
