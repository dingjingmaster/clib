#ifndef CLIB_PATH_H
#define CLIB_PATH_H

#include <clib/macro.h>

#include <stdarg.h>
#include <stdbool.h>

C_BEGIN_EXTERN_C

/** @brief 判断路径是否为当前平台的绝对路径。 */
C_API bool c_path_is_absolute (const char* path);
C_API const char* c_path_skip_root (const char* path);

/**
 * @brief 拼接两个路径片段。
 * @return 使用 c_free() 释放的独立路径；失败返回 NULL 并设置 errno。
 */
C_API char* c_path_join (const char* left, const char* right);

/**
 * @brief 获取路径最后一个分量。
 * @return 使用 c_free() 释放的独立字符串；空路径返回 "."。
 */
C_API char* c_path_basename (const char* path);

/**
 * @brief 获取路径所在目录分量。
 * @return 使用 c_free() 释放的独立字符串；无目录或空路径返回 "."。
 */
C_API char* c_path_dirname (const char* path);
C_API char* c_build_path (const char* separator, const char* first, ...);
C_API char* c_build_filename (const char* first, ...);
C_API char* c_build_pathv (const char* separator, const char* const* elements);
C_API char* c_build_filenamev (const char* const* elements);
C_API char* c_path_canonicalize (const char* path, const char* relativeTo);

C_END_EXTERN_C

#endif
