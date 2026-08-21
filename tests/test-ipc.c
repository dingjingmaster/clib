#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX umask/stat declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include <clib/ipc.h>

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#if !defined(_WIN32)
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

static int echo_message (CIpcServer* server, int clientFd, const CIpcMessage* request, void* userData)
{
    const char prefix[] = "echo:";
    char       reply[128];
    size_t     replyLen;

    (void)server;
    (void)userData;

    assert (request != NULL);
    assert (request->type == 7);
    assert ((request->flags & C_IPC_FLAG_REQUEST) != 0);

    memcpy (reply, prefix, sizeof (prefix) - 1U);
    replyLen = sizeof (prefix) - 1U;
    if (request->data_len > 0U) {
        assert (request->data != NULL);
        assert (replyLen + request->data_len < sizeof (reply));
        memcpy (reply + replyLen, request->data, request->data_len);
        replyLen += request->data_len;
    }

    return c_ipc_server_reply (clientFd, request->type, reply, replyLen);
}

static int notify_message (CIpcServer* server, int clientFd, const CIpcMessage* request, void* userData)
{
    int* count = (int*)userData;

    (void)server;
    (void)clientFd;

    assert (request != NULL);
    assert (request->type == 8);
    assert ((request->flags & C_IPC_FLAG_NOTIFY) != 0);
    ++*count;
    return 0;
}

int main (void)
{
    char        path[128];
    CIpcServer* server;
    CIpcClient* client;
    CIpcMessage response;
    char        responseBuffer[128];
    int         notifyCount = 0;
    int         result;

#if defined(_WIN32)
    server = c_ipc_server_new ("clib-ipc-unsupported", 1, echo_message, NULL);
    assert (server == NULL);
    assert (errno == ENOTSUP);
    return 0;
#else
    snprintf (path, sizeof (path), "/tmp/clib-test-ipc-%ld.sock", (long)getpid ());
    unlink (path);

    assert (c_ipc_server_new (NULL, 1, echo_message, NULL) == NULL && errno == EINVAL);
    assert (c_ipc_client_new (NULL) == NULL && errno == EINVAL);
    assert (c_ipc_client_send (NULL, 1, C_IPC_FLAG_REQUEST, NULL, 0, NULL, NULL, 0) == -1 && errno == EINVAL);

    server = c_ipc_server_new (path, 2, echo_message, NULL);
    assert (server != NULL);
    assert (c_ipc_server_get_socket_mode (server) == 0U);
    assert (c_ipc_server_set_socket_mode (server, 0600U) == 0);
    assert (c_ipc_server_get_socket_mode (server) == 0600U);
    assert (strcmp (c_ipc_server_socket_path (server), path) == 0);
    assert (!c_ipc_server_is_running (server));
    {
        mode_t      previousMask;
        struct stat status;

        previousMask = umask (0777);
        assert (c_ipc_server_start (server) == 0);
        umask (previousMask);
        assert (stat (path, &status) == 0);
        assert (((unsigned int)status.st_mode & 0777U) == 0600U);
    }
    assert (c_ipc_server_is_running (server));
    assert (c_ipc_server_set_socket_mode (server, 0666U) == -1 && errno == EBUSY);

    client = c_ipc_client_new (path);
    assert (client != NULL);
    assert (strcmp (c_ipc_client_socket_path (client), path) == 0);

    memset (&response, 0, sizeof (response));
    memset (responseBuffer, 0, sizeof (responseBuffer));
    result = c_ipc_client_send (client, 7, C_IPC_FLAG_REQUEST, "abc", 3, &response, responseBuffer,
                                sizeof (responseBuffer));
    assert (result == 0);
    assert (response.type == 7);
    assert ((response.flags & C_IPC_FLAG_RESPONSE) != 0);
    assert (response.data_len == 8);
    assert (memcmp (response.data, "echo:abc", response.data_len) == 0);

    c_ipc_client_free (client);
    c_ipc_server_stop (server);
    assert (!c_ipc_server_is_running (server));
    c_ipc_server_free (server);

    server = c_ipc_server_new (path, 1, notify_message, &notifyCount);
    assert (server != NULL);
    assert (c_ipc_server_start (server) == 0);
    assert (c_ipc_client_send_to_path (path, 8, C_IPC_FLAG_NOTIFY, NULL, 0, NULL, NULL, 0, 1000, 0) == 0);
    c_ipc_server_stop (server);
    c_ipc_server_free (server);
    unlink (path);
    assert (notifyCount == 1);

    {
        char invalidPath[128];
        CError* error = NULL;
        const char* message;

        snprintf (invalidPath, sizeof (invalidPath), "/tmp/clib-test-ipc-missing-%ld/server.sock", (long)getpid ());
        server = c_ipc_server_new (invalidPath, 1, echo_message, NULL);
        assert (server != NULL);
        assert (c_ipc_server_start_full (server, &error) == -1);
        assert (error != NULL);
        assert (c_error_domain (error) == c_ipc_error_quark ());
        message = c_error_message (error);
        assert (message != NULL);
        assert (strstr (message, "bind ipc socket") != NULL);
        assert (strstr (message, invalidPath) != NULL);
        c_error_clear (&error);
        c_ipc_server_free (server);
    }

    return 0;
#endif
}
