#ifndef CLIB_SYSTEM_INFO_H
#define CLIB_SYSTEM_INFO_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/** @brief 获取当前用户名副本，使用 c_free() 释放。 */
C_API int c_system_get_user_name (char** value);

/** @brief 获取用户主目录副本，使用 c_free() 释放。 */
C_API int c_system_get_home_dir (char** value);

/** @brief 获取临时目录副本，使用 c_free() 释放。 */
C_API int c_system_get_temp_dir (char** value);

/** @brief 获取主机名副本，使用 c_free() 释放。 */
C_API int c_system_get_host_name (char** value);

/** @brief 获取用户数据目录副本，使用 c_free() 释放。 */
C_API int c_system_get_user_data_dir (char** value);

/** @brief 获取用户配置目录副本，使用 c_free() 释放。 */
C_API int c_system_get_user_config_dir (char** value);

/** @brief 获取用户缓存目录副本，使用 c_free() 释放。 */
C_API int c_system_get_user_cache_dir (char** value);

/** @brief 获取用户运行时目录副本，使用 c_free() 释放。 */
C_API int c_system_get_user_runtime_dir (char** value);

/** @brief 获取用户状态目录副本，使用 c_free() 释放。 */
C_API int c_system_get_user_state_dir (char** value);

/**
 * @brief 获取系统数据目录列表；结果使用 c_strv_free() 释放。
 */
C_API int c_system_get_system_data_dirs (char*** values, size_t* count);

/**
 * @brief 获取系统配置目录列表；结果使用 c_strv_free() 释放。
 */
C_API int c_system_get_system_config_dirs (char*** values, size_t* count);

C_END_EXTERN_C

#endif
