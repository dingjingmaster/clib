#ifndef CLIB_CHANNEL_H
#define CLIB_CHANNEL_H

#include <clib/charset.h>
#include <clib/macro.h>
#include <clib/quark.h>
#include <clib/source.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CChannel CChannel;

typedef enum
{
    C_CHANNEL_ERROR_FBIG = 1,
    C_CHANNEL_ERROR_INVAL,
    C_CHANNEL_ERROR_IO,
    C_CHANNEL_ERROR_ISDIR,
    C_CHANNEL_ERROR_NOSPC,
    C_CHANNEL_ERROR_NXIO,
    C_CHANNEL_ERROR_OVERFLOW,
    C_CHANNEL_ERROR_PIPE,
    C_CHANNEL_ERROR_FAILED
} CChannelError;

typedef enum
{
    C_CHANNEL_READ,
    C_CHANNEL_WRITE,
    C_CHANNEL_APPEND,
    C_CHANNEL_READ_WRITE
} CChannelMode;

typedef enum
{
    C_CHANNEL_BUFFER_NONE,
    C_CHANNEL_BUFFER_FULL,
    C_CHANNEL_BUFFER_LINE
} CChannelBufferMode;

typedef enum
{
    C_CHANNEL_FLAG_NONE = 0,
    C_CHANNEL_FLAG_APPEND = 1u << 0,
    C_CHANNEL_FLAG_READABLE = 1u << 1,
    C_CHANNEL_FLAG_WRITABLE = 1u << 2,
    C_CHANNEL_FLAG_SEEKABLE = 1u << 3,
    C_CHANNEL_FLAG_BUFFERED = 1u << 4
} CChannelFlags;

C_API CQuark        c_channel_error_quark (void);
C_API CChannelError c_channel_error_from_errno (int errorNumber);

/** @brief 打开同步文件 Channel。 */
C_API CChannel* c_channel_open (const char* path, CChannelMode mode);

/** @brief 从文件描述符创建同步 Channel；内部复制 descriptor，关闭 Channel 不关闭原 descriptor。 */
C_API CChannel* c_channel_open_fd (int descriptor, CChannelMode mode);

/** @brief 增加 Channel 引用；Channel 不承诺跨线程共享语义。 */
C_API CChannel* c_channel_ref (CChannel* channel);

/** @brief 释放一个 Channel 引用；最后一个引用按 close-on-unref 状态处理底层流。 */
C_API void c_channel_unref (CChannel* channel);

C_API int c_channel_set_close_on_unref (CChannel* channel, bool closeOnUnref);
C_API int c_channel_get_close_on_unref (const CChannel* channel, bool* closeOnUnref);

/** @brief 读取最多 size 字节；transferred 可为 NULL。 */
C_API int c_channel_read (CChannel* channel, void* data, size_t size, size_t* transferred);

/** @brief 写入最多 size 字节；transferred 可为 NULL。 */
C_API int c_channel_write (CChannel* channel, const void* data, size_t size, size_t* transferred);

/** @brief 刷新写缓冲。 */
C_API int c_channel_flush (CChannel* channel);

/** @brief 查询最近一次读取是否到达 EOF。 */
C_API bool c_channel_eof (const CChannel* channel);

/** @brief 按 origin 移动文件位置；仅支持可定位的普通文件 Channel。 */
C_API int c_channel_seek (CChannel* channel, long offset, int origin);
/** @brief 获取当前文件位置。 */
C_API int c_channel_tell (const CChannel* channel, long* offset);
C_API int c_channel_get_flags (const CChannel* channel, unsigned int* flags);
C_API int c_channel_set_buffered (CChannel* channel, bool buffered);
C_API int c_channel_get_buffered (const CChannel* channel, bool* buffered);
C_API int c_channel_set_buffer_size (CChannel* channel, size_t size);
C_API int c_channel_get_buffer_size (const CChannel* channel, size_t* size);
C_API int c_channel_set_buffering (CChannel* channel, CChannelBufferMode mode, size_t size);
C_API int c_channel_get_buffering (const CChannel* channel, CChannelBufferMode* mode, size_t* size);
C_API int c_channel_set_encoding (CChannel* channel, CCharsetEncoding encoding);
C_API int c_channel_get_encoding (const CChannel* channel, CCharsetEncoding* encoding);
C_API int c_channel_set_line_terminator (CChannel* channel, CStringView terminator);
C_API int c_channel_get_line_terminator (const CChannel* channel, CStringView* terminator);
/** @brief 读取并消费一个字节；value 可为 NULL。 */
C_API int c_channel_read_char (CChannel* channel, unsigned char* value);
/** @brief 读取剩余数据并返回拥有型 NUL 终止字节串；size 可为 NULL。 */
C_API int      c_channel_read_to_end (CChannel* channel, char** data, size_t* size);
C_API int      c_channel_get_fd (const CChannel* channel, int* descriptor);
C_API int      c_channel_get_poll_handle (const CChannel* channel, intptr_t* handle);
C_API CSource* c_channel_watch (CContext* context, CChannel* channel, short events, CSourceFunc func, void* userData);

/**
 * @brief 读取一行并返回拥有型 NUL 终止字符串。
 * @note 返回的字符串由调用方使用 c_free() 释放；length 可为 NULL。行尾的 `\\n` 会被保留，`\\r` 不特殊处理。
 *       EOF 且没有任何字节时返回 -1 并设置 `ENOENT`。
 */
C_API int c_channel_read_line (CChannel* channel, char** line, size_t* length);

/**
 * @brief 读取一行并返回行终止符起始偏移。
 * @param terminatorPosition: 接收行终止符起始偏移；未遇到终止符但读到字节时写入 `SIZE_MAX`，可为 NULL。
 * @note 其他语义与 `c_channel_read_line()` 相同。
 */
C_API int c_channel_read_line_full (CChannel* channel, char** line, size_t* length, size_t* terminatorPosition);

/**
 * @brief 按行读取并将指定源编码转换为 UTF-8。
 * @note 返回的字符串由调用方使用 c_free() 释放，length 可为 NULL，行尾的 `\\n` 会被保留。
 */
C_API int c_channel_read_line_utf8 (CChannel* channel, CCharsetEncoding encoding, char** line, size_t* length);
C_API int c_channel_read_line_to_utf8 (CChannel* channel, char** line, size_t* length);

/** @brief 将 UTF-8 字节视图转换为指定内置编码后写入 Channel；transferred 可为 NULL。 */
C_API int c_channel_write_utf8 (CChannel* channel, CCharsetEncoding encoding, CStringView text, size_t* transferred);
C_API int c_channel_write_string (CChannel* channel, CStringView text, size_t* transferred);

/** @brief 关闭并释放 Channel，可以传入 NULL。 */
C_API bool c_channel_close (CChannel* channel);

C_END_EXTERN_C

#endif
