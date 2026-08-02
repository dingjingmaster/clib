#ifndef CLIB_ENVIRONMENT_H
#define CLIB_ENVIRONMENT_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

/** @brief 获取环境变量的独立副本，结果使用 c_free() 释放。 */
C_API char* c_environment_get (const char* name);

/** @brief 设置环境变量；成功返回 0，失败返回 -1 并设置 errno。 */
C_API int c_environment_set (const char* name, const char* value, bool overwrite);

/** @brief 删除环境变量；成功返回 0，失败返回 -1 并设置 errno。 */
C_API int c_environment_unset (const char* name);

C_END_EXTERN_C

#endif
