#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX socket declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "ipc.h"

#include <clib/memory.h>
#include <clib/poll.h>
#include <clib/thread.h>
#include <clib/thread-pool.h>
#include <clib/unix.h>

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#else
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>
#endif

typedef struct _CIpcPacketHeader CIpcPacketHeader;
typedef struct _CIpcTask         CIpcTask;

struct _CIpcPacketHeader
{
    uint32_t magic;
    uint32_t version;
    uint32_t type;
    uint32_t flags;
    uint32_t dataLen;
    uint32_t reserved;
};

struct _CIpcServer
{
    char                  socketPath[C_IPC_PATH_MAX];
    size_t                workerCount;
    size_t                maxPayloadSize;
    uint32_t              backlog;
    uint32_t              socketMode;
    uint32_t              ioTimeoutMs;
    CIpcServerMessageFunc messageFunc;
    void*                 userData;
    int                   listenFd;
    int                   wakePipe[2];
    bool                  stopRequested;
    bool                  running;
    CThread*              acceptThread;
    CThreadPool*          workerPool;
};

struct _CIpcClient
{
    char     socketPath[C_IPC_PATH_MAX];
    size_t   maxPayloadSize;
    uint32_t ioTimeoutMs;
};

struct _CIpcTask
{
    CIpcServer* server;
    int         clientFd;
};

static int  c_ipc_copy_socket_path (char out[C_IPC_PATH_MAX], const char* socketPath);
static int  c_ipc_close_fd (int* fd);
static int  c_ipc_set_socket_timeout (int fd, uint32_t timeoutMs);
static int  c_ipc_send_all (int fd, const void* data, size_t size);
static int  c_ipc_recv_all (int fd, void* data, size_t size);
static int  c_ipc_send_packet (int fd, uint32_t type, uint32_t flags, const void* data, size_t dataLen);
static int  c_ipc_recv_packet_alloc (int fd, size_t maxPayloadSize, CIpcMessage* message, uint8_t** payload);
static int  c_ipc_recv_packet_into (int fd, size_t maxPayloadSize, CIpcMessage* message, void* responseBuffer,
                                    size_t responseBufferCap);
static int  c_ipc_connect_to_path (const char* socketPath, uint32_t timeoutMs);
static int  c_ipc_set_error_from_errno (CError** error, int errorNumber, const char* message);
static int  c_ipc_set_path_error_from_errno (CError** error, int errorNumber, const char* operation, const char* path);
static void c_ipc_accept_thread (void* userData);
static void c_ipc_worker_task (void* task, void* userData);

CQuark c_ipc_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-ipc-error-quark");
    return quark;
}

CIpcError c_ipc_error_from_errno (int errorNumber)
{
    switch (errorNumber) {
    case EINVAL:
        return C_IPC_ERROR_INVALID_ARGUMENT;
    case ENOTSUP:
        return C_IPC_ERROR_NOT_SUPPORTED;
    case ENOTCONN:
        return C_IPC_ERROR_NOT_RUNNING;
    case ETIMEDOUT:
        return C_IPC_ERROR_TIMEOUT;
    case EPROTO:
        return C_IPC_ERROR_PROTOCOL;
    case EMSGSIZE:
        return C_IPC_ERROR_TOO_LARGE;
    case ENOBUFS:
        return C_IPC_ERROR_BUFFER_TOO_SMALL;
    case EADDRINUSE:
        return C_IPC_ERROR_ADDRESS_IN_USE;
    default:
        return C_IPC_ERROR_FAILED;
    }
}

CIpcServer* c_ipc_server_new (const char* socketPath, size_t workerCount, CIpcServerMessageFunc messageFunc,
                              void* userData)
{
    CIpcServer* server;

#if defined(_WIN32)
    (void)socketPath;
    (void)workerCount;
    (void)messageFunc;
    (void)userData;
    errno = ENOTSUP;
    return NULL;
#else
    if (socketPath == NULL || messageFunc == NULL) {
        errno = EINVAL;
        return NULL;
    }

    server = (CIpcServer*)c_calloc (1, sizeof (*server));
    if (server == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    if (c_ipc_copy_socket_path (server->socketPath, socketPath) != 0) {
        c_free (server);
        return NULL;
    }

    server->workerCount = workerCount == 0U ? C_IPC_DEFAULT_WORKER_COUNT : workerCount;
    server->maxPayloadSize = C_IPC_DEFAULT_MAX_PAYLOAD_SIZE;
    server->backlog = C_IPC_DEFAULT_BACKLOG;
    server->socketMode = 0U;
    server->ioTimeoutMs = C_IPC_DEFAULT_TIMEOUT_MS;
    server->messageFunc = messageFunc;
    server->userData = userData;
    server->listenFd = -1;
    server->wakePipe[0] = -1;
    server->wakePipe[1] = -1;
    return server;
#endif
}

int c_ipc_server_start (CIpcServer* server)
{
    return c_ipc_server_start_full (server, NULL);
}

int c_ipc_server_start_full (CIpcServer* server, CError** error)
{
#if defined(_WIN32)
    (void)server;
    (void)error;
    errno = ENOTSUP;
    return -1;
#else
    struct sockaddr_un address;
    int                savedErrno;

    if (server == NULL) {
        errno = EINVAL;
        (void)c_ipc_set_error_from_errno (error, EINVAL, "ipc server is null");
        return -1;
    }
    if (server->running) {
        return 0;
    }

    server->listenFd = socket (AF_UNIX, SOCK_STREAM, 0);
    if (server->listenFd < 0) {
        savedErrno = errno;
        (void)c_ipc_set_error_from_errno (error, savedErrno, "create ipc socket failed");
        errno = savedErrno;
        return -1;
    }
    if (c_unix_set_fd_nonblocking (server->listenFd, true) != 0) {
        savedErrno = errno;
        c_ipc_server_stop (server);
        (void)c_ipc_set_error_from_errno (error, savedErrno, "set ipc socket nonblocking failed");
        errno = savedErrno;
        return -1;
    }

    memset (&address, 0, sizeof (address));
    address.sun_family = AF_UNIX;
    memcpy (address.sun_path, server->socketPath, strlen (server->socketPath) + 1U);

    (void)unlink (server->socketPath);
    if (bind (server->listenFd, (const struct sockaddr*)&address, sizeof (address)) != 0) {
        savedErrno = errno;
        c_ipc_server_stop (server);
        (void)c_ipc_set_path_error_from_errno (error, savedErrno, "bind ipc socket", server->socketPath);
        errno = savedErrno;
        return -1;
    }
    if (listen (server->listenFd, (int)server->backlog) != 0) {
        savedErrno = errno;
        c_ipc_server_stop (server);
        (void)c_ipc_set_path_error_from_errno (error, savedErrno, "listen ipc socket", server->socketPath);
        errno = savedErrno;
        return -1;
    }
    if (server->socketMode != 0U && chmod (server->socketPath, (mode_t)server->socketMode) != 0) {
        savedErrno = errno;
        c_ipc_server_stop (server);
        (void)c_ipc_set_path_error_from_errno (error, savedErrno, "chmod ipc socket", server->socketPath);
        errno = savedErrno;
        return -1;
    }

    if (c_unix_open_pipe (server->wakePipe, O_CLOEXEC | O_NONBLOCK) != 0) {
        savedErrno = errno;
        c_ipc_server_stop (server);
        (void)c_ipc_set_error_from_errno (error, savedErrno, "open ipc wake pipe failed");
        errno = savedErrno;
        return -1;
    }

    server->workerPool = c_thread_pool_new (server->workerCount, c_ipc_worker_task, NULL);
    if (server->workerPool == NULL) {
        savedErrno = errno;
        c_ipc_server_stop (server);
        (void)c_ipc_set_error_from_errno (error, savedErrno, "create ipc worker pool failed");
        errno = savedErrno;
        return -1;
    }

    server->stopRequested = false;
    server->running = true;
    server->acceptThread = c_thread_new (c_ipc_accept_thread, server);
    if (server->acceptThread == NULL) {
        savedErrno = errno;
        c_ipc_server_stop (server);
        (void)c_ipc_set_error_from_errno (error, savedErrno, "create ipc accept thread failed");
        errno = savedErrno;
        return -1;
    }

    return 0;
#endif
}

void c_ipc_server_stop (CIpcServer* server)
{
#if defined(_WIN32)
    (void)server;
#else
    char wakeByte = 'x';

    if (server == NULL) {
        return;
    }
    server->stopRequested = true;
    if (server->wakePipe[1] >= 0) {
        (void)write (server->wakePipe[1], &wakeByte, 1U);
    }
    if (server->acceptThread != NULL) {
        (void)c_thread_join (server->acceptThread);
        (void)c_thread_free (server->acceptThread);
        server->acceptThread = NULL;
    }
    if (server->workerPool != NULL) {
        (void)c_thread_pool_close (server->workerPool);
        (void)c_thread_pool_join (server->workerPool);
        (void)c_thread_pool_free (server->workerPool);
        server->workerPool = NULL;
    }

    (void)c_ipc_close_fd (&server->listenFd);
    (void)c_ipc_close_fd (&server->wakePipe[0]);
    (void)c_ipc_close_fd (&server->wakePipe[1]);
    if (server->socketPath[0] != '\0') {
        (void)unlink (server->socketPath);
    }
    server->running = false;
    server->stopRequested = false;
#endif
}

void c_ipc_server_free (CIpcServer* server)
{
    if (server == NULL) {
        return;
    }
    c_ipc_server_stop (server);
    c_free (server);
}

const char* c_ipc_server_socket_path (const CIpcServer* server)
{
    return server == NULL ? NULL : server->socketPath;
}

bool c_ipc_server_is_running (const CIpcServer* server)
{
    return server != NULL && server->running;
}

int c_ipc_server_set_socket_mode (CIpcServer* server, unsigned int mode)
{
    if (server == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (server->running) {
        errno = EBUSY;
        return -1;
    }
    server->socketMode = mode & 0777U;
    return 0;
}

unsigned int c_ipc_server_get_socket_mode (const CIpcServer* server)
{
    if (server == NULL) {
        errno = EINVAL;
        return 0U;
    }
    return server->socketMode;
}

int c_ipc_server_send (int clientFd, uint32_t type, uint32_t flags, const void* data, size_t dataLen)
{
    return c_ipc_send_packet (clientFd, type, flags, data, dataLen);
}

int c_ipc_server_reply (int clientFd, uint32_t type, const void* data, size_t dataLen)
{
    return c_ipc_send_packet (clientFd, type, C_IPC_FLAG_RESPONSE, data, dataLen);
}

CIpcClient* c_ipc_client_new (const char* socketPath)
{
    CIpcClient* client;

#if defined(_WIN32)
    (void)socketPath;
    errno = ENOTSUP;
    return NULL;
#else
    if (socketPath == NULL) {
        errno = EINVAL;
        return NULL;
    }
    client = (CIpcClient*)c_calloc (1, sizeof (*client));
    if (client == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    if (c_ipc_copy_socket_path (client->socketPath, socketPath) != 0) {
        c_free (client);
        return NULL;
    }
    client->maxPayloadSize = C_IPC_DEFAULT_MAX_PAYLOAD_SIZE;
    client->ioTimeoutMs = C_IPC_DEFAULT_TIMEOUT_MS;
    return client;
#endif
}

void c_ipc_client_free (CIpcClient* client)
{
    c_free (client);
}

const char* c_ipc_client_socket_path (const CIpcClient* client)
{
    return client == NULL ? NULL : client->socketPath;
}

int c_ipc_client_send (CIpcClient* client, uint32_t type, uint32_t flags, const void* data, size_t dataLen,
                       CIpcMessage* response, void* responseBuffer, size_t responseBufferCap)
{
    if (client == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_ipc_client_send_to_path (client->socketPath, type, flags, data, dataLen, response, responseBuffer,
                                      responseBufferCap, client->ioTimeoutMs, client->maxPayloadSize);
}

int c_ipc_client_send_to_path (const char* socketPath, uint32_t type, uint32_t flags, const void* data, size_t dataLen,
                               CIpcMessage* response, void* responseBuffer, size_t responseBufferCap,
                               uint32_t timeoutMs, size_t maxPayloadSize)
{
    int fd;
    int result;

    if (response != NULL) {
        memset (response, 0, sizeof (*response));
    }
    if (maxPayloadSize == 0U) {
        maxPayloadSize = C_IPC_DEFAULT_MAX_PAYLOAD_SIZE;
    }
    if (timeoutMs == 0U) {
        timeoutMs = C_IPC_DEFAULT_TIMEOUT_MS;
    }

    fd = c_ipc_connect_to_path (socketPath, timeoutMs);
    if (fd < 0) {
        return -1;
    }

    result = c_ipc_send_packet (fd, type, flags, data, dataLen);
    if (result != 0) {
        int savedErrno = errno;

        (void)c_ipc_close_fd (&fd);
        errno = savedErrno;
        return -1;
    }
    if (responseBuffer == NULL) {
        (void)c_ipc_close_fd (&fd);
        return 0;
    }

    result = c_ipc_recv_packet_into (fd, maxPayloadSize, response, responseBuffer, responseBufferCap);
    {
        int savedErrno = errno;

        (void)c_ipc_close_fd (&fd);
        errno = savedErrno;
    }
    return result;
}

static int c_ipc_copy_socket_path (char out[C_IPC_PATH_MAX], const char* socketPath)
{
    size_t length;

    if (out == NULL || socketPath == NULL) {
        errno = EINVAL;
        return -1;
    }
    length = strlen (socketPath);
    if (length == 0U || length >= C_IPC_PATH_MAX) {
        errno = EINVAL;
        return -1;
    }
    memset (out, 0, C_IPC_PATH_MAX);
    memcpy (out, socketPath, length);
    out[length] = '\0';
    return 0;
}

static int c_ipc_set_error_from_errno (CError** error, int errorNumber, const char* message)
{
    char buffer[512];

    if (error == NULL) {
        return 0;
    }

    (void)snprintf (buffer, sizeof (buffer), "%s: %s", message == NULL ? "ipc operation failed" : message,
                    strerror (errorNumber));
    return c_error_set (error, c_ipc_error_quark (), (int32_t)c_ipc_error_from_errno (errorNumber), buffer);
}

static int c_ipc_set_path_error_from_errno (CError** error, int errorNumber, const char* operation, const char* path)
{
    char buffer[512];

    if (error == NULL) {
        return 0;
    }

    (void)snprintf (buffer, sizeof (buffer), "%s '%s' failed: %s",
                    operation == NULL ? "ipc path operation" : operation, path == NULL ? "" : path,
                    strerror (errorNumber));
    return c_error_set (error, c_ipc_error_quark (), (int32_t)c_ipc_error_from_errno (errorNumber), buffer);
}

static int c_ipc_close_fd (int* fd)
{
    if (fd == NULL || *fd < 0) {
        return 0;
    }
#if defined(_WIN32)
    if (_close (*fd) != 0) {
#else
    while (close (*fd) != 0) {
        if (errno == EINTR)
            continue;
#endif
        *fd = -1;
        return -1;
    }
    *fd = -1;
    return 0;
}

static int c_ipc_set_socket_timeout (int fd, uint32_t timeoutMs)
{
#if defined(_WIN32)
    (void)fd;
    (void)timeoutMs;
    errno = ENOTSUP;
    return -1;
#else
    struct timeval timeout;

    if (fd < 0) {
        errno = EINVAL;
        return -1;
    }
    timeout.tv_sec = (time_t)(timeoutMs / 1000U);
    timeout.tv_usec = (suseconds_t)((timeoutMs % 1000U) * 1000U);
    if (setsockopt (fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof (timeout)) != 0 ||
        setsockopt (fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof (timeout)) != 0) {
        return -1;
    }
    return 0;
#endif
}

static int c_ipc_send_all (int fd, const void* data, size_t size)
{
#if defined(_WIN32)
    (void)fd;
    (void)data;
    (void)size;
    errno = ENOTSUP;
    return -1;
#else
    const uint8_t* current = (const uint8_t*)data;

    while (size > 0U) {
        ssize_t written;

        written = send (fd, current, size,
#if defined(MSG_NOSIGNAL)
                        MSG_NOSIGNAL
#else
                        0
#endif
        );
        if (written < 0) {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                errno = ETIMEDOUT;
            return -1;
        }
        if (written == 0) {
            errno = EPROTO;
            return -1;
        }
        current += (size_t)written;
        size -= (size_t)written;
    }
    return 0;
#endif
}

static int c_ipc_recv_all (int fd, void* data, size_t size)
{
#if defined(_WIN32)
    (void)fd;
    (void)data;
    (void)size;
    errno = ENOTSUP;
    return -1;
#else
    uint8_t* current = (uint8_t*)data;

    while (size > 0U) {
        ssize_t received;

        received = recv (fd, current, size, 0);
        if (received < 0) {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                errno = ETIMEDOUT;
            return -1;
        }
        if (received == 0) {
            errno = EPROTO;
            return -1;
        }
        current += (size_t)received;
        size -= (size_t)received;
    }
    return 0;
#endif
}

static int c_ipc_send_packet (int fd, uint32_t type, uint32_t flags, const void* data, size_t dataLen)
{
    CIpcPacketHeader header;

    if (fd < 0 || (data == NULL && dataLen != 0U)) {
        errno = EINVAL;
        return -1;
    }
    if (dataLen > (size_t)UINT32_MAX) {
        errno = EMSGSIZE;
        return -1;
    }

    memset (&header, 0, sizeof (header));
    header.magic = C_IPC_MAGIC;
    header.version = C_IPC_VERSION;
    header.type = type;
    header.flags = flags;
    header.dataLen = (uint32_t)dataLen;

    if (c_ipc_send_all (fd, &header, sizeof (header)) != 0) {
        return -1;
    }
    if (dataLen == 0U) {
        return 0;
    }
    return c_ipc_send_all (fd, data, dataLen);
}

static int c_ipc_recv_packet_alloc (int fd, size_t maxPayloadSize, CIpcMessage* message, uint8_t** payload)
{
    CIpcPacketHeader header;

    if (fd < 0 || message == NULL || payload == NULL) {
        errno = EINVAL;
        return -1;
    }
    memset (message, 0, sizeof (*message));
    *payload = NULL;
    if (c_ipc_recv_all (fd, &header, sizeof (header)) != 0) {
        return -1;
    }
    if (header.magic != C_IPC_MAGIC || header.version != C_IPC_VERSION) {
        errno = EPROTO;
        return -1;
    }
    if ((size_t)header.dataLen > maxPayloadSize) {
        errno = EMSGSIZE;
        return -1;
    }

    message->type = header.type;
    message->flags = header.flags;
    message->data_len = (size_t)header.dataLen;
    if (message->data_len == 0U) {
        return 0;
    }

    *payload = (uint8_t*)c_malloc (message->data_len);
    if (*payload == NULL) {
        errno = ENOMEM;
        return -1;
    }
    if (c_ipc_recv_all (fd, *payload, message->data_len) != 0) {
        int savedErrno = errno;

        c_free (*payload);
        *payload = NULL;
        errno = savedErrno;
        return -1;
    }
    message->data = *payload;
    return 0;
}

static int c_ipc_recv_packet_into (int fd, size_t maxPayloadSize, CIpcMessage* message, void* responseBuffer,
                                   size_t responseBufferCap)
{
    CIpcPacketHeader header;

    if (fd < 0 || message == NULL || (responseBuffer == NULL && responseBufferCap != 0U)) {
        errno = EINVAL;
        return -1;
    }
    memset (message, 0, sizeof (*message));
    if (c_ipc_recv_all (fd, &header, sizeof (header)) != 0) {
        return -1;
    }
    if (header.magic != C_IPC_MAGIC || header.version != C_IPC_VERSION) {
        errno = EPROTO;
        return -1;
    }
    if ((size_t)header.dataLen > maxPayloadSize) {
        errno = EMSGSIZE;
        return -1;
    }
    if ((size_t)header.dataLen > responseBufferCap) {
        errno = ENOBUFS;
        return -1;
    }

    message->type = header.type;
    message->flags = header.flags;
    message->data_len = (size_t)header.dataLen;
    if (message->data_len == 0U) {
        return 0;
    }
    if (c_ipc_recv_all (fd, responseBuffer, message->data_len) != 0) {
        return -1;
    }
    message->data = (const uint8_t*)responseBuffer;
    return 0;
}

static int c_ipc_connect_to_path (const char* socketPath, uint32_t timeoutMs)
{
#if defined(_WIN32)
    (void)socketPath;
    (void)timeoutMs;
    errno = ENOTSUP;
    return -1;
#else
    struct sockaddr_un address;
    CPollFd            pollFd;
    int                fd;
    int                result;
    int                socketError;
    socklen_t          socketErrorLen;

    if (socketPath == NULL || strlen (socketPath) >= sizeof (address.sun_path)) {
        errno = EINVAL;
        return -1;
    }

    fd = socket (AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }
    if (c_unix_set_fd_nonblocking (fd, true) != 0) {
        int savedErrno = errno;

        (void)c_ipc_close_fd (&fd);
        errno = savedErrno;
        return -1;
    }

    memset (&address, 0, sizeof (address));
    address.sun_family = AF_UNIX;
    memcpy (address.sun_path, socketPath, strlen (socketPath) + 1U);

    result = connect (fd, (const struct sockaddr*)&address, sizeof (address));
    if (result != 0) {
        if (errno != EINPROGRESS) {
            int savedErrno = errno;

            (void)c_ipc_close_fd (&fd);
            errno = savedErrno;
            return -1;
        }

        pollFd.handle = fd;
        pollFd.events = C_POLL_OUT;
        pollFd.revents = 0;
        result = c_poll_wait (&pollFd, 1, timeoutMs);
        if (result == 0) {
            (void)c_ipc_close_fd (&fd);
            errno = ETIMEDOUT;
            return -1;
        }
        if (result < 0) {
            int savedErrno = errno;

            (void)c_ipc_close_fd (&fd);
            errno = savedErrno;
            return -1;
        }

        socketError = 0;
        socketErrorLen = sizeof (socketError);
        if (getsockopt (fd, SOL_SOCKET, SO_ERROR, &socketError, &socketErrorLen) != 0 || socketError != 0) {
            (void)c_ipc_close_fd (&fd);
            errno = socketError == 0 ? EPROTO : socketError;
            return -1;
        }
    }

    if (c_unix_set_fd_nonblocking (fd, false) != 0 || c_ipc_set_socket_timeout (fd, timeoutMs) != 0) {
        int savedErrno = errno;

        (void)c_ipc_close_fd (&fd);
        errno = savedErrno;
        return -1;
    }
    return fd;
#endif
}

static void c_ipc_accept_thread (void* userData)
{
#if defined(_WIN32)
    (void)userData;
#else
    CIpcServer* server = (CIpcServer*)userData;

    while (server != NULL && !server->stopRequested) {
        CPollFd fds[2];
        int     ready;

        fds[0].handle = server->listenFd;
        fds[0].events = C_POLL_IN;
        fds[0].revents = 0;
        fds[1].handle = server->wakePipe[0];
        fds[1].events = C_POLL_IN;
        fds[1].revents = 0;

        ready = c_poll_wait (fds, 2, UINT32_MAX);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if ((fds[1].revents & C_POLL_IN) != 0) {
            char buffer[32];

            while (read (server->wakePipe[0], buffer, sizeof (buffer)) > 0) {
            }
        }
        if ((fds[0].revents & C_POLL_IN) == 0) {
            continue;
        }

        for (;;) {
            int       clientFd;
            CIpcTask* task;

            clientFd = accept (server->listenFd, NULL, NULL);
            if (clientFd < 0) {
                if (errno == EINTR)
                    continue;
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    break;
                server->stopRequested = true;
                break;
            }
            if (c_unix_set_fd_nonblocking (clientFd, false) != 0 ||
                c_ipc_set_socket_timeout (clientFd, server->ioTimeoutMs) != 0) {
                (void)c_ipc_close_fd (&clientFd);
                continue;
            }

            task = (CIpcTask*)c_malloc (sizeof (*task));
            if (task == NULL) {
                (void)c_ipc_close_fd (&clientFd);
                continue;
            }
            task->server = server;
            task->clientFd = clientFd;
            if (c_thread_pool_push (server->workerPool, task) != 0) {
                c_free (task);
                (void)c_ipc_close_fd (&clientFd);
                if (errno != EBUSY)
                    server->stopRequested = true;
            }
        }
    }
#endif
}

static void c_ipc_worker_task (void* task, void* userData)
{
#if defined(_WIN32)
    (void)task;
    (void)userData;
#else
    CIpcTask*   ipcTask = (CIpcTask*)task;
    CIpcMessage message;
    uint8_t*    payload = NULL;
    int         clientFd;

    (void)userData;

    if (ipcTask == NULL) {
        return;
    }
    clientFd = ipcTask->clientFd;
    if (ipcTask->server != NULL &&
        c_ipc_recv_packet_alloc (clientFd, ipcTask->server->maxPayloadSize, &message, &payload) == 0) {
        (void)ipcTask->server->messageFunc (ipcTask->server, clientFd, &message, ipcTask->server->userData);
    }
    c_free (payload);
    (void)c_ipc_close_fd (&clientFd);
    c_free (ipcTask);
#endif
}
