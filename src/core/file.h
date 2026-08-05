#ifndef CLIB_FILE_H
#define CLIB_FILE_H

#include <clib/macro.h>
#include <clib/quark.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef enum
{
    C_FILE_ERROR_FAILED = 1,
    C_FILE_ERROR_EXIST,
    C_FILE_ERROR_IS_DIRECTORY,
    C_FILE_ERROR_NOT_FOUND,
    C_FILE_ERROR_PERMISSION_DENIED,
    C_FILE_ERROR_TOO_MANY_OPEN_FILES,
    C_FILE_ERROR_FILENAME_TOO_LONG
} CFileError;

C_API CQuark c_file_error_quark (void);
C_API CFileError c_file_error_from_errno (int errorNumber);

typedef enum
{
    C_FILE_TYPE_UNKNOWN,
    C_FILE_TYPE_REGULAR,
    C_FILE_TYPE_DIRECTORY,
    C_FILE_TYPE_SYMLINK,
    C_FILE_TYPE_REPARSE,
    C_FILE_TYPE_SPECIAL
} CFileType;

typedef enum
{
    C_FILE_TEST_EXISTS = 1u << 0,
    C_FILE_TEST_IS_REGULAR = 1u << 1,
    C_FILE_TEST_IS_DIRECTORY = 1u << 2,
    C_FILE_TEST_IS_SYMLINK = 1u << 3,
    C_FILE_TEST_IS_EXECUTABLE = 1u << 4
} CFileTest;

/**
 * @brief 查询路径的文件类型。
 * @param path: 平台原生窄字符路径。
 * @param follow: 是否跟随符号链接；Windows reparse point 不会被猜测为 POSIX 符号链接。
 * @param type: 接收文件类型的位置，不可为 NULL。
 * @return 成功返回 0；参数或平台查询失败返回 -1 并设置 errno。
 * @note follow 为 false 时 POSIX 断链也会成功返回 C_FILE_TYPE_SYMLINK。
 */
C_API int c_file_query_type (const char* path, bool follow, CFileType* type);

/**
 * @brief 读取符号链接的原始目标。
 * @param path: 平台原生窄字符符号链接路径。
 * @param target: 接收使用 c_free() 释放的目标副本的位置，不可为 NULL。
 * @return 成功返回 0；参数、非链接、平台不支持或读取失败返回 -1 并设置 errno。
 * @note 相对目标保持相对，不解析、不规范化、不拼接父目录；Windows reparse point 首轮返回 ENOTSUP。
 */
C_API int c_file_read_link (const char* path, char** target);

/**
 * @brief 读取文件的全部二进制内容。
 * @param path: 平台原生窄字符路径。
 * @param data: 接收使用 c_free() 释放的数据缓冲区，不可为 NULL。
 * @param size: 接收数据长度的位置，不可为 NULL。
 * @return 成功返回 0；参数、打开、定位、分配或读取失败返回 -1 并设置 errno。
 * @note 空文件也会返回一个可释放的缓冲区，长度为 0。
 */
C_API int c_file_read_all (const char* path, void** data, size_t* size);

/**
 * @brief 写入完整的二进制内容并覆盖目标文件。
 * @param path: 平台原生窄字符路径。
 * @param data: 待写入数据；size 为 0 时可为 NULL。
 * @param size: 数据长度。
 * @return 成功返回 0；参数、打开、写入或关闭失败返回 -1 并设置 errno。
 */
C_API int c_file_write_all (const char* path, const void* data, size_t size);

/**
 * @brief 通过同目录临时文件原子替换写入完整二进制内容。
 * @param path: 平台原生窄字符路径。
 * @param data: 待写入数据；size 为 0 时可为 NULL。
 * @param size: 数据长度。
 * @return 成功返回 0；参数、临时文件、写入或替换失败返回 -1 并设置 errno。
 * @note 不承诺断电后的持久化；失败时原目标内容保持不变。
 */
C_API int c_file_write_all_atomic (const char* path, const void* data, size_t size);

/** @brief 获取普通文件大小；失败返回 -1 并设置 errno。 */
C_API int c_file_size (const char* path, size_t* size);

/**
 * @brief 安全创建空临时文件并返回其路径。
 * @param path: 接收使用 c_free() 释放的路径副本的位置，不可为 NULL。
 * @return 成功返回 0；参数、目录、创建、关闭或分配失败返回 -1 并设置 errno。
 * @note 文件在函数返回时已经创建并关闭；调用方负责使用后删除文件和释放路径。
 */
C_API int c_file_create_temp (char** path);
/**
 * @brief 安全创建并打开空临时文件，返回路径和平台文件描述符。
 * @param path: 接收使用 c_free() 释放的路径副本的位置，不可为 NULL。
 * @param fd: 接收打开的文件描述符的位置，不可为 NULL。
 * @return 成功返回 0；参数、目录、创建或分配失败返回 -1 并设置 errno。
 * @note 成功后调用方负责关闭 fd、删除文件和释放路径。
 */
C_API int c_file_open_temp (char** path, int* fd);
C_API int c_file_open_temp_template (const char* templatePath, char** path, int* fd);
C_API int c_file_create_temp_template (const char* templatePath, char** path);
C_API int c_mkstemp (char* templatePath);
C_API int c_mkstemp_full (char* templatePath, int flags, unsigned int mode);

/**
 * @brief 重命名文件并在目标已存在时替换目标。
 * @param source: 源文件路径。
 * @param destination: 目标文件路径。
 * @return 成功返回 0；参数或平台重命名失败返回 -1 并设置 errno。
 * @note 只承诺平台重命名语义，不承诺跨文件系统或断电场景下的原子性。
 */
C_API int c_file_rename (const char* source, const char* destination);

/**
 * @brief 设置文件权限模式。
 * @param path: 文件路径。
 * @param mode: 平台权限模式；Windows 只解释可写位。
 * @return 成功返回 0；参数或平台操作失败返回 -1 并设置 errno。
 */
C_API int c_file_set_mode (const char* path, unsigned int mode);
/** @brief 获取文件权限模式；Windows 返回可读/可写映射。 */
C_API int  c_file_get_mode (const char* path, unsigned int* mode);
C_API bool c_file_test (const char* path, CFileTest test);
C_API int  c_file_get_contents (const char* path, void** data, size_t* size);
C_API int  c_file_set_contents (const char* path, const void* data, size_t size);
C_API int  c_file_set_contents_atomic (const char* path, const void* data, size_t size);

C_END_EXTERN_C

#endif
