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

    process = c_process_spawn (executable, arguments, sizeof (arguments) / sizeof (arguments[0]) - 1);
    if (process == NULL || c_process_free (process)) {
        c_process_free (process);
        return 1;
    }
    if (c_process_wait (process, &exitCode) != 0 || exitCode != 7 || !c_process_free (process)) {
        c_process_free (process);
        return 2;
    }
    errno = 0;
    if (c_process_wait (NULL, &exitCode) != -1 || errno != EINVAL) {
        return 3;
    }
    return 0;
}
