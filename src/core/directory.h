#ifndef CLIB_DIRECTORY_H
#define CLIB_DIRECTORY_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 读取目录中的直接子项名称。
 * @param path: 平台原生窄字符目录路径。
 * @param count: 接收结果数量的位置，不可为 NULL。
 * @return 使用 c_strv_free() 释放的字符串数组；失败返回 NULL 并设置 errno。
 * @note 结果不包含 `.` 和 `..`，不递归进入子目录。
 */
C_API char** c_directory_list (const char* path, size_t* count);

/** @brief 创建单层目录，不递归创建父目录。 */
C_API int c_directory_create (const char* path);

/** @brief 递归创建目录及缺失的父目录；已有目录视为成功。 */
C_API int c_directory_create_parents (const char* path);

/** @brief 删除空目录。 */
C_API int c_directory_remove (const char* path);

C_END_EXTERN_C

#endif
