#ifndef CLIB_CHANNEL_H
#define CLIB_CHANNEL_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CChannel CChannel;

typedef enum
{
    C_CHANNEL_READ,
    C_CHANNEL_WRITE,
    C_CHANNEL_APPEND
} CChannelMode;

/** @brief 打开同步文件 Channel。 */
C_API CChannel* c_channel_open (const char* path, CChannelMode mode);

/** @brief 读取最多 size 字节，并通过 transferred 返回实际读取量。 */
C_API int c_channel_read (CChannel* channel, void* data, size_t size, size_t* transferred);

/** @brief 写入最多 size 字节，并通过 transferred 返回实际写入量。 */
C_API int c_channel_write (CChannel* channel, const void* data, size_t size, size_t* transferred);

/** @brief 关闭并释放 Channel，可以传入 NULL。 */
C_API bool c_channel_close (CChannel* channel);

C_END_EXTERN_C

#endif
