#ifndef CLIB_PATH_H
#define CLIB_PATH_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

/** @brief 判断路径是否为当前平台的绝对路径。 */
C_API bool c_path_is_absolute (const char* path);

/**
 * @brief 拼接两个路径片段。
 * @return 使用 c_free() 释放的独立路径；失败返回 NULL 并设置 errno。
 */
C_API char* c_path_join (const char* left, const char* right);

C_END_EXTERN_C

#endif
