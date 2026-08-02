#ifndef CLIB_POLL_H
#define CLIB_POLL_H

#include <clib/macro.h>

#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct
{
    intptr_t handle;
    short    events;
    short    revents;
} CPollFd;

enum
{
    C_POLL_IN = 1,
    C_POLL_OUT = 2,
    C_POLL_ERR = 4,
    C_POLL_HUP = 8
};

/** @brief 等待文件描述符或平台句柄事件；返回就绪数量，失败返回 -1。 */
C_API int c_poll_wait (CPollFd* fds, size_t count, uint32_t timeoutMs);

C_END_EXTERN_C

#endif
