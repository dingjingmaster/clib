#include <clib/async-queue.h>
#include <clib/memory.h>
#include <clib/process.h>

#include <assert.h>
#include <clib/thread.h>

#include <errno.h>
#include <string.h>
#if !defined(_WIN32)
#include <unistd.h>
#endif

typedef struct
{
    CProcess* process;
    int       exitCode;
    int       result;
} WaitProcess;

typedef struct
{
    CProcess* process;
    int       exitCode;
    int       result;
} SharedWaitProcess;

typedef struct
{
    CProcess*    process;
    CAsyncQueue* started;
    size_t       observations;
} ObserveProcess;

typedef struct
{
    CProcess*    process;
    CAsyncQueue* started;
    char         output[32];
    size_t       transferred;
    int          errorCode;
    int          result;
} ReadProcess;

static void wait_process_worker (void* userData)
{
    WaitProcess* state = (WaitProcess*)userData;

    state->result = c_process_wait (state->process, &state->exitCode);
}

static void shared_wait_process_worker (void* userData)
{
    SharedWaitProcess* state = (SharedWaitProcess*)userData;

    state->result = c_process_wait_shared (state->process, &state->exitCode);
}

static void observe_process_worker (void* userData)
{
    ObserveProcess* state = (ObserveProcess*)userData;
    size_t          index;

    if (c_async_queue_push (state->started, NULL) != 0)
        return;
    for (index = 0; index < 100000; ++index) {
        (void)c_process_is_running (state->process);
        ++state->observations;
    }
}

static void read_process_worker (void* userData)
{
    ReadProcess* state = (ReadProcess*)userData;

    if (c_async_queue_push (state->started, NULL) != 0)
        return;
    state->output[0] = 'X';
    state->transferred = 99;
    state->result = c_process_read_stdout_timeout (state->process, state->output, sizeof (state->output) - 1,
                                                   &state->transferred, 1000);
    state->errorCode = errno;
}

int main (void)
{
    assert (c_spawn_error_quark () != C_QUARK_INVALID);
    assert (c_spawn_error_from_errno (ENOEXEC) == C_SPAWN_ERROR_NOEXEC &&
            c_spawn_error_from_errno (ENOENT) == C_SPAWN_ERROR_NOT_FOUND &&
            c_spawn_error_from_errno (EINVAL) == C_SPAWN_ERROR_FAILED);
    int            exitCode;
    CProcess*      process;
    CProcessOwner* owner;
    char*          syncOutput = NULL;
    char*          syncError = NULL;
    size_t         syncOutputSize = 0;
    size_t         syncErrorSize = 0;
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
    const char* largeSyncArguments[] = {
#if defined(_WIN32)
        "cmd.exe", "/C",
        "powershell -NoProfile -Command \"$s='x' * 131072; [Console]::Error.Write($s); [Console]::Out.Write($s)\"",
        NULL
#else
        "sh", "-c",
        "i=0; while [ $i -lt 2048 ]; do printf '%064d' 0; printf '%064d' 1 >&2; i=$((i+1)); done",
        NULL
#endif
    };
    const char* syncArguments[] = {
#if defined(_WIN32)
        "cmd.exe", "/C", "echo sync-output && echo sync-error 1>&2 && exit 6", NULL
#else
        "sh", "-c", "printf sync-output; printf sync-error >&2; exit 6", NULL
#endif
    };
    const char* environment[] = {"CLIB_TEST_PROCESS_ENV=yes", NULL};
    char        output[64] = {0};
    char        errorOutput[64] = {0};
    size_t      transferred;

    assert (c_spawn_exit_error_quark () != C_QUARK_INVALID);
    assert (c_spawn_check_wait_status (0, &exitCode) == 0 && exitCode == 0);
    errno = 0;
    assert (c_spawn_check_wait_status (-1, &exitCode) == -1 && errno == ECHILD);

    if (c_spawn_sync (NULL, executable, syncArguments, 3, NULL, &syncOutput, &syncOutputSize, &syncError,
                      &syncErrorSize, &exitCode) != 0 ||
        exitCode != 6 || syncOutputSize < strlen ("sync-output") ||
        memcmp (syncOutput, "sync-output", strlen ("sync-output")) != 0 || syncErrorSize < strlen ("sync-error") ||
        memcmp (syncError, "sync-error", strlen ("sync-error")) != 0) {
        c_free (syncOutput);
        c_free (syncError);
        return 38;
    }
    c_free (syncOutput);
    c_free (syncError);

    if (c_spawn_command_line_sync (
#if defined(_WIN32)
            "cmd.exe /C exit 5",
#else
            "sh -c 'exit 5'",
#endif
            &exitCode) != 0 ||
        exitCode != 5) {
        return 39;
    }
    process = c_spawn_command_line_async (
#if defined(_WIN32)
        "cmd.exe /C exit 4"
#else
        "sh -c 'exit 4'"
#endif
    );
    if (process == NULL || c_process_wait (process, &exitCode) != 0 || exitCode != 4 || !c_process_free (process)) {
        c_process_free (process);
        return 40;
    }

    syncOutput = NULL;
    syncError = NULL;
    syncOutputSize = 0;
    syncErrorSize = 0;
    if (c_spawn_sync (NULL, executable, largeSyncArguments, 3, NULL, &syncOutput, &syncOutputSize, &syncError,
                      &syncErrorSize, &exitCode) != 0 ||
        exitCode != 0 || syncOutputSize < 131072 || syncErrorSize < 131072) {
        c_free (syncOutput);
        c_free (syncError);
        return 41;
    }
    c_free (syncOutput);
    c_free (syncError);

    owner = c_process_owner_spawn (executable, arguments, sizeof (arguments) / sizeof (arguments[0]) - 1, NULL, NULL);
    if (owner == NULL || c_process_owner_wait (owner, &exitCode) != 0 || exitCode != 7 ||
        !c_process_owner_free (owner)) {
        c_process_owner_free (owner);
        return 34;
    }
    owner = c_process_owner_spawn (executable, terminateArguments,
                                   sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1, NULL, NULL);
    if (owner == NULL || c_process_owner_wait_timeout (owner, 1, &exitCode) != -1 || errno != ETIMEDOUT ||
        c_process_owner_terminate (owner) != 0 || !c_process_owner_free (owner)) {
        c_process_owner_free (owner);
        return 35;
    }
#if defined(_WIN32)
    errno = 0;
    if (c_process_owner_spawn_group (executable, terminateArguments,
                                     sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1, NULL,
                                     NULL) != NULL ||
        errno != ENOTSUP) {
        return 36;
    }
#else
    owner = c_process_owner_spawn_group (executable, terminateArguments,
                                         sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1, NULL, NULL);
    if (owner == NULL || c_process_owner_wait_timeout (owner, 1, &exitCode) != -1 || errno != ETIMEDOUT ||
        c_process_owner_terminate (owner) != 0 || !c_process_owner_free (owner)) {
        c_process_owner_free (owner);
        return 37;
    }
#endif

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

    process = c_process_spawn (executable, arguments, sizeof (arguments) / sizeof (arguments[0]) - 1);
    if (process == NULL) {
        return 1;
    }
    {
        CThread*          firstThread;
        CThread*          secondThread;
        SharedWaitProcess first = {process, -1, -1};
        SharedWaitProcess second = {process, -1, -1};

        firstThread = c_thread_new (shared_wait_process_worker, &first);
        secondThread = c_thread_new (shared_wait_process_worker, &second);
        if (firstThread == NULL || secondThread == NULL || !c_thread_join (firstThread) ||
            !c_thread_join (secondThread) || !c_thread_free (firstThread) || !c_thread_free (secondThread) ||
            first.result != 0 || second.result != 0 || first.exitCode != 7 || second.exitCode != 7 ||
            !c_process_free (process)) {
            c_thread_free (firstThread);
            c_thread_free (secondThread);
            c_process_free (process);
            return 1;
        }
    }
    process = c_process_spawn (executable, terminateArguments,
                               sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1);
    if (process == NULL) {
        return 1;
    }
    {
        if (c_process_wait_shared_timeout (process, 1, &exitCode) != -1 || errno != ETIMEDOUT) {
            c_process_free (process);
            return 1;
        }
        if (c_process_terminate (process) != 0) {
            c_process_free (process);
            return 1;
        }
        if (c_process_wait_shared_timeout (process, 1000, &exitCode) != 0) {
            c_process_free (process);
            return 1;
        }
        if (!c_process_free (process)) {
            c_process_free (process);
            return 1;
        }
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
        ObserveProcess state = {process, NULL, 0};
        CAsyncQueue*   started = c_async_queue_new (NULL);
        CThread*       observeThread;
        void*          signal;

        if (started == NULL) {
            c_process_free (process);
            return 4;
        }
        state.started = started;
        observeThread = c_thread_new (observe_process_worker, &state);
        if (observeThread == NULL || !c_async_queue_pop_timeout (started, &signal, 1000) ||
            c_process_terminate (process) != 0 || !c_thread_join (observeThread) || !c_thread_free (observeThread) ||
            state.observations == 0 || c_process_wait (process, &exitCode) != 0 || !c_process_free (process)) {
            c_thread_free (observeThread);
            c_process_free (process);
            c_async_queue_free (started);
            return 4;
        }
        c_async_queue_free (started);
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
#if !defined(_WIN32)
    {
        const char* searchArguments[] = {"sh", "-c", "exit 0", NULL};

        process = c_process_spawn_search_path ("sh", searchArguments,
                                               sizeof (searchArguments) / sizeof (searchArguments[0]) - 1, environment);
        if (process == NULL || c_process_wait (process, &exitCode) != 0 || exitCode != 0 || !c_process_free (process)) {
            c_process_free (process);
            return 6;
        }
    }
#endif
#if !defined(_WIN32)
    {
        const char* directoryArguments[] = {"sh", "-c", "pwd", NULL};

        process = c_process_spawn_with_pipes_directory (
            executable, directoryArguments, sizeof (directoryArguments) / sizeof (directoryArguments[0]) - 1, NULL,
            "/tmp");
        memset (output, 0, sizeof (output));
        if (process == NULL ||
            c_process_read_stdout_timeout (process, output, sizeof (output) - 1, &transferred, 1000) != 0 ||
            transferred == 0 || output[transferred - 1] != '\n' || strncmp (output, "/tmp", 4) != 0 ||
            c_process_wait (process, &exitCode) != 0 || exitCode != 0 || !c_process_free (process)) {
            c_process_free (process);
            return 6;
        }
    }
#endif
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
        !c_process_close_stdout (process) || !c_process_close_stdout (process) || !c_process_close_stderr (process) ||
        !c_process_close_stderr (process) || !c_process_free (process)) {
        c_process_free (process);
        return 7;
    }
    process = c_spawn_async_with_pipes (NULL, executable, pipeArguments,
                                        sizeof (pipeArguments) / sizeof (pipeArguments[0]) - 1, NULL);
    output[0] = 'X';
    transferred = 99;
    if (process == NULL ||
        c_process_write_stdin (process, "pipe-input\n", sizeof ("pipe-input\n") - 1, &transferred) != 0 ||
        transferred != sizeof ("pipe-input\n") - 1 || !c_process_close_stdin (process) ||
        c_process_read_stdout_timeout (process, output, sizeof (output) - 1, &transferred, 1000) != 0 ||
        transferred < strlen ("pipe-output") || memcmp (output, "pipe-output", strlen ("pipe-output")) != 0 ||
        c_process_wait (process, &exitCode) != 0 || exitCode != 0 || !c_process_close_stdout (process) ||
        !c_process_close_stderr (process) || !c_process_free (process)) {
        c_process_free (process);
        return 42;
    }
#if !defined(_WIN32)
    {
        int         outputPipe[2] = {-1, -1};
        const char* fdArguments[] = {"sh", "-c", "printf fd-output", NULL};
        char        fdOutput[32] = {0};
        ssize_t     readResult;

        if (pipe (outputPipe) != 0) {
            return 43;
        }
        process = c_spawn_async_with_fds (NULL, "sh", fdArguments, sizeof (fdArguments) / sizeof (fdArguments[0]) - 1,
                                          NULL, -1, outputPipe[1], -1);
        close (outputPipe[1]);
        readResult = read (outputPipe[0], fdOutput, sizeof (fdOutput) - 1);
        close (outputPipe[0]);
        if (process == NULL || readResult < 0 || strcmp (fdOutput, "fd-output") != 0 ||
            c_process_wait (process, &exitCode) != 0 || exitCode != 0 || !c_process_free (process)) {
            c_process_free (process);
            return 43;
        }
    }
#endif
    process = c_process_spawn_with_pipes (executable, terminateArguments,
                                          sizeof (terminateArguments) / sizeof (terminateArguments[0]) - 1, NULL);
    if (process == NULL) {
        c_process_free (process);
        return 8;
    }
    {
        ReadProcess state = {process, c_async_queue_new (NULL), {0}, 0, 0, -1};
        CThread*    readThread;
        void*       signal;

        if (state.started == NULL) {
            c_process_free (process);
            return 8;
        }
        readThread = c_thread_new (read_process_worker, &state);
        if (readThread == NULL || !c_async_queue_pop_timeout (state.started, &signal, 1000) ||
            c_process_terminate (process) != 0 || !c_process_close_stdout (process) || !c_thread_join (readThread) ||
            !c_thread_free (readThread) || c_process_wait_timeout (process, 1000, &exitCode) != 0 ||
            !c_process_close_stdin (process) || !c_process_close_stderr (process) ||
            !((state.result == 0 && state.transferred == 0) ||
              (state.result == -1 && state.errorCode == EINVAL && state.transferred == 99))) {
            c_thread_free (readThread);
            c_process_free (process);
            c_async_queue_free (state.started);
            return 8;
        }
        if (!c_process_free (process)) {
            c_async_queue_free (state.started);
            return 8;
        }
        c_async_queue_free (state.started);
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
