#include <clib/process.h>
#include <clib/thread.h>

#include <errno.h>
#include <string.h>

typedef struct
{
    CProcess* process;
    int       exitCode;
    int       result;
} WaitProcess;

static void wait_process_worker (void* userData)
{
    WaitProcess* state = (WaitProcess*)userData;

    state->result = c_process_wait (state->process, &state->exitCode);
}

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
    const char* environmentArguments[] = {"cmd.exe", "/C", "exit", "0", NULL};
#else
    const char* terminateArguments[] = {"sh", "-c", "sleep 10", NULL};
    const char* environmentArguments[] = {"sh", "-c", "test \"$CLIB_TEST_PROCESS_ENV\" = yes", NULL};
#endif
#if defined(_WIN32)
    const char* pipeArguments[] = {"cmd.exe", "/C", "set /p value= && echo pipe-output && echo pipe-error 1>&2", NULL};
#else
    const char* pipeArguments[] = {
        "sh", "-c", "read value; test \"$value\" = pipe-input; printf pipe-output; printf pipe-error >&2", NULL};
#endif
    const char* environment[] = {"CLIB_TEST_PROCESS_ENV=yes", NULL};
    char        output[64] = {0};
    char        errorOutput[64] = {0};
    size_t      transferred;

    process = c_process_spawn (executable, arguments, sizeof (arguments) / sizeof (arguments[0]) - 1);
    if (process == NULL || c_process_free (process)) {
        c_process_free (process);
        return 1;
    }
    if (c_process_wait (process, &exitCode) != 0 || exitCode != 7 || c_process_is_running (process) ||
        !c_process_free (process)) {
        c_process_free (process);
        return 2;
    }
    process = c_process_spawn (executable, terminateArguments,
                               sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1);
    if (process == NULL) {
        return 3;
    }
    if (!c_process_is_running (process)) {
        c_process_free (process);
        return 3;
    }
    errno = 0;
    if (c_process_wait_timeout (process, 1, &exitCode) != -1 || errno != ETIMEDOUT ||
        c_process_terminate (process) != 0 || c_process_wait (process, &exitCode) != 0 || !c_process_free (process)) {
        c_process_free (process);
        return 4;
    }

    process = c_process_spawn (executable, terminateArguments,
                               sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1);
    if (process == NULL) {
        return 4;
    }
    {
        WaitProcess state = {process, -1, -1};
        CThread*    waitThread;

        if (!c_process_is_running (process)) {
            c_process_free (process);
            return 4;
        }
        waitThread = c_thread_new (wait_process_worker, &state);
        if (waitThread == NULL || c_process_terminate (process) != 0 || !c_thread_join (waitThread) ||
            !c_thread_free (waitThread) || state.result != 0 || !c_process_free (process)) {
            c_thread_free (waitThread);
            c_process_free (process);
            return 4;
        }
    }
    errno = 0;
    if (c_process_wait (NULL, &exitCode) != -1 || errno != EINVAL) {
        return 5;
    }
    errno = 0;
    if (c_process_is_running (NULL) || errno != EINVAL) {
        return 5;
    }
    process = c_process_spawn_with_environment (executable, environmentArguments,
                                                sizeof (environmentArguments) / sizeof (environmentArguments[0]) - 1,
                                                environment);
    if (process == NULL || c_process_wait (process, &exitCode) != 0 || exitCode != 0 || !c_process_free (process)) {
        c_process_free (process);
        return 6;
    }
    process = c_process_spawn_with_pipes (executable, pipeArguments,
                                          sizeof (pipeArguments) / sizeof (pipeArguments[0]) - 1, NULL);
    output[0] = 'X';
    transferred = 99;
    if (process == NULL ||
        c_process_read_stdout_timeout (process, output, sizeof (output) - 1, &transferred, 1) != -1 ||
        errno != ETIMEDOUT || output[0] != 'X' || transferred != 99 ||
        c_process_write_stdin (process, "pipe-input\n", sizeof ("pipe-input\n") - 1, &transferred) != 0 ||
        transferred != sizeof ("pipe-input\n") - 1 || !c_process_close_stdin (process) ||
        c_process_read_stdout_timeout (process, output, sizeof (output) - 1, &transferred, 1000) != 0 ||
        transferred < strlen ("pipe-output") || memcmp (output, "pipe-output", strlen ("pipe-output")) != 0 ||
        c_process_read_stderr_timeout (process, errorOutput, sizeof (errorOutput) - 1, &transferred, 1000) != 0 ||
        transferred < strlen ("pipe-error") || memcmp (errorOutput, "pipe-error", strlen ("pipe-error")) != 0 ||
        c_process_read_stdout_timeout (process, output, sizeof (output) - 1, &transferred, 1000) != 0 ||
        transferred != 0 ||
        c_process_read_stderr_timeout (process, errorOutput, sizeof (errorOutput) - 1, &transferred, 1000) != 0 ||
        transferred != 0 || c_process_wait (process, &exitCode) != 0 || exitCode != 0 ||
        !c_process_close_stdout (process) || !c_process_close_stderr (process) || !c_process_free (process)) {
        c_process_free (process);
        return 7;
    }
    process = c_process_spawn_with_pipes (executable, terminateArguments,
                                          sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1, NULL);
    output[0] = 'X';
    transferred = 99;
    if (process == NULL ||
        c_process_read_stdout_timeout (process, output, sizeof (output) - 1, &transferred, 1) != -1 ||
        errno != ETIMEDOUT || output[0] != 'X' || transferred != 99 || c_process_terminate (process) != 0 ||
        c_process_wait_timeout (process, 1000, &exitCode) != 0 || !c_process_close_stdin (process) ||
        !c_process_close_stdout (process) || !c_process_close_stderr (process) || !c_process_free (process)) {
        c_process_free (process);
        return 8;
    }
    process = c_process_spawn (executable, terminateArguments,
                               sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1);
    if (process == NULL || c_process_terminate (process) != 0 || c_process_wait (process, &exitCode) != 0 ||
        !c_process_free (process)) {
        c_process_free (process);
        return 9;
    }
    return 0;
}
