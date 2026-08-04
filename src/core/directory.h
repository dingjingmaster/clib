#ifndef CLIB_DIRECTORY_H
#define CLIB_DIRECTORY_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CDirectory CDirectory;

/** @brief 打开目录迭代器；失败返回 NULL 并设置 errno。 */
C_API CDirectory* c_directory_open (const char* path);

/**
 * @brief 读取下一项目录名称。
 * @param directory: 已打开的目录迭代器。
 * @param name: 接收借用名称的位置，不可为 NULL。
 * @return 1 表示得到一项，0 表示迭代结束，-1 表示失败。
 * @note 名称只在下一次调用或释放迭代器前有效；结果不包含 `.` 和 `..`。
 */
C_API int c_directory_next (CDirectory* directory, const char** name);

/** @brief 将目录迭代器回到首项之前；失败返回 -1 并设置 errno。 */
C_API int c_directory_rewind (CDirectory* directory);

/** @brief 关闭并释放目录迭代器。 */
C_API void c_directory_free (CDirectory* directory);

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
/** @brief 创建单层目录并指定 POSIX 权限模式；Windows 忽略 mode。 */
C_API int c_directory_create_with_mode (const char* path, unsigned int mode);

/** @brief 递归创建目录及缺失的父目录；已有目录视为成功。 */
C_API int c_directory_create_parents (const char* path);
/** @brief 递归创建目录及缺失父目录并指定 POSIX 权限模式；Windows 忽略 mode。 */
C_API int c_directory_create_parents_with_mode (const char* path, unsigned int mode);

/**
 * @brief 创建唯一的空临时目录。
 * @param path: 接收调用方拥有路径的位置，不可为 NULL。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 目录使用平台临时目录，成功后由调用方使用 c_directory_remove() 删除并使用 c_free() 释放路径；不递归清理内容。
 */
C_API int c_directory_create_temp (char** path);

/** @brief 删除空目录。 */
C_API int c_directory_remove (const char* path);

/**
 * @brief 非跟随符号链接/reparse point 递归删除目录树。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 失败不回滚已删除项；拒绝空路径、`.`、`..` 和文件系统根目录。
 */
C_API int c_directory_remove_recursive (const char* path);

C_END_EXTERN_C

#endif
