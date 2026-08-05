#ifndef CLIB_FILE_MAPPING_H
#define CLIB_FILE_MAPPING_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CFileMapping CFileMapping;

/** @brief 以只读方式打开并映射整个文件。失败返回 NULL 并设置 errno。 */
C_API CFileMapping* c_file_mapping_open (const char* path);
C_API CFileMapping* c_file_mapping_ref (CFileMapping* mapping);
C_API void          c_file_mapping_unref (CFileMapping* mapping);

/** @brief 获取映射数据的只读地址；空文件返回 NULL。 */
C_API const void* c_file_mapping_data (const CFileMapping* mapping);

/** @brief 获取映射文件大小。 */
C_API size_t c_file_mapping_size (const CFileMapping* mapping);

/** @brief 释放文件映射对象，可以传入 NULL。 */
C_API void c_file_mapping_free (CFileMapping* mapping);

C_END_EXTERN_C

#endif
