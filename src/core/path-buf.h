#ifndef CLIB_PATH_BUF_H
#define CLIB_PATH_BUF_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CPathBuf CPathBuf;

/** 创建路径缓冲区。 */
C_API CPathBuf* c_path_buf_new (const char* path);
/** 释放路径缓冲区。 */
C_API void c_path_buf_free (CPathBuf* path);
/** 追加路径片段。 */
C_API int c_path_buf_push (CPathBuf* path, const char* part);
/** 删除最后一个路径片段。 */
C_API int c_path_buf_pop (CPathBuf* path);
/** 规范化路径字符串，不访问文件系统。 */
C_API int c_path_buf_normalize (CPathBuf* path);
/** 获取当前路径的借用字符串。 */
C_API const char* c_path_buf_get (const CPathBuf* path);
/** 获取当前路径字节长度。 */
C_API size_t c_path_buf_size (const CPathBuf* path);

C_END_EXTERN_C

#endif
