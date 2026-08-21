#ifndef CLIB_IPC_H
#define CLIB_IPC_H

#include <clib/macro.h>
#include <clib/quark.h>
#include <clib/error.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

#define C_IPC_MAGIC                    0x43495043U
#define C_IPC_VERSION                  1U
#define C_IPC_PATH_MAX                 108U
#define C_IPC_DEFAULT_BACKLOG          64U
#define C_IPC_DEFAULT_WORKER_COUNT     20U
#define C_IPC_DEFAULT_MAX_PAYLOAD_SIZE (1024U * 1024U)
#define C_IPC_DEFAULT_TIMEOUT_MS       5000U

#define C_IPC_FLAG_REQUEST             0x00000001U
#define C_IPC_FLAG_RESPONSE            0x00000002U
#define C_IPC_FLAG_NOTIFY              0x00000004U
#define C_IPC_FLAG_ERROR               0x00000008U

typedef struct _CIpcServer CIpcServer;
typedef struct _CIpcClient CIpcClient;

typedef enum
{
    C_IPC_ERROR_FAILED = 1,
    C_IPC_ERROR_INVALID_ARGUMENT,
    C_IPC_ERROR_NOT_SUPPORTED,
    C_IPC_ERROR_NOT_RUNNING,
    C_IPC_ERROR_TIMEOUT,
    C_IPC_ERROR_PROTOCOL,
    C_IPC_ERROR_TOO_LARGE,
    C_IPC_ERROR_BUFFER_TOO_SMALL,
    C_IPC_ERROR_ADDRESS_IN_USE
} CIpcError;

typedef struct
{
    uint32_t       type;
    uint32_t       flags;
    const uint8_t* data;
    size_t         data_len;
} CIpcMessage;

typedef int (*CIpcServerMessageFunc) (CIpcServer* server, int clientFd, const CIpcMessage* request, void* userData);

C_API CQuark    c_ipc_error_quark (void);
C_API CIpcError c_ipc_error_from_errno (int errorNumber);

C_API CIpcServer* c_ipc_server_new (const char* socketPath, size_t workerCount, CIpcServerMessageFunc messageFunc,
                                    void* userData);
C_API int         c_ipc_server_start (CIpcServer* server);
C_API int         c_ipc_server_start_full (CIpcServer* server, CError** error);
C_API void        c_ipc_server_stop (CIpcServer* server);
C_API void        c_ipc_server_free (CIpcServer* server);
C_API const char* c_ipc_server_socket_path (const CIpcServer* server);
C_API bool        c_ipc_server_is_running (const CIpcServer* server);
C_API int         c_ipc_server_set_socket_mode (CIpcServer* server, unsigned int mode);
C_API unsigned int c_ipc_server_get_socket_mode (const CIpcServer* server);
C_API int         c_ipc_server_send (int clientFd, uint32_t type, uint32_t flags, const void* data, size_t dataLen);
C_API int         c_ipc_server_reply (int clientFd, uint32_t type, const void* data, size_t dataLen);

C_API CIpcClient* c_ipc_client_new (const char* socketPath);
C_API void        c_ipc_client_free (CIpcClient* client);
C_API const char* c_ipc_client_socket_path (const CIpcClient* client);
C_API int         c_ipc_client_send (CIpcClient* client, uint32_t type, uint32_t flags, const void* data, size_t dataLen,
                                     CIpcMessage* response, void* responseBuffer, size_t responseBufferCap);
C_API int         c_ipc_client_send_to_path (const char* socketPath, uint32_t type, uint32_t flags, const void* data,
                                             size_t dataLen, CIpcMessage* response, void* responseBuffer,
                                             size_t responseBufferCap, uint32_t timeoutMs, size_t maxPayloadSize);

C_END_EXTERN_C

#endif
