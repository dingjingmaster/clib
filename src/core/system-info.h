#ifndef CLIB_SYSTEM_INFO_H
#define CLIB_SYSTEM_INFO_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/** @brief 获取当前用户名副本，使用 c_free() 释放。 */
C_API int c_system_get_user_name (char** value);

/** @brief 获取真实用户名副本，使用 c_free() 释放。 */
C_API int c_system_get_real_name (char** value);

/** @brief 获取用户主目录副本，使用 c_free() 释放。 */
C_API int c_system_get_home_dir (char** value);

/** @brief 获取临时目录副本，使用 c_free() 释放。 */
C_API int c_system_get_temp_dir (char** value);

/** @brief 获取当前工作目录副本，使用 c_free() 释放。 */
C_API int c_system_get_current_dir (char** value);

/** @brief 获取当前 locale 的字符集名称副本，使用 c_free() 释放。 */
C_API int c_system_get_codeset (char** value);
/** @brief 获取当前进程 locale 名称副本，使用 c_free() 释放。 */
C_API int c_system_get_locale (char** value);

/** @brief 获取当前字符集副本并报告是否为 UTF-8，副本使用 c_free() 释放。 */
C_API int c_system_get_charset (char** value, bool* isUtf8);

/** @brief 获取控制台字符集名称副本，使用 c_free() 释放。 */
C_API int c_system_get_console_charset (char** value);

/**
 * @brief 获取语言环境名称列表；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。
 */
C_API int c_system_get_language_names (char*** values, size_t* count);

/**
 * @brief 按指定 locale category 获取语言环境名称列表；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。
 */
C_API int c_system_get_language_names_with_category (const char* category, char*** values, size_t* count);

/**
 * @brief 获取 locale 的降级变体列表；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。
 */
C_API int c_system_get_locale_variants (const char* locale, char*** values, size_t* count);

/** @brief 获取主机名副本，使用 c_free() 释放。 */
C_API int c_system_get_host_name (char** value);

/** @brief 获取当前系统可用处理器数量；无法查询时返回 1。 */
C_API int c_system_get_num_processors (int* value);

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
 * @brief 获取系统数据目录列表；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。
 */
C_API int c_system_get_system_data_dirs (char*** values, size_t* count);

/**
 * @brief 获取系统配置目录列表；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。
 */
C_API int c_system_get_system_config_dirs (char*** values, size_t* count);

/**
 * @brief 查询 OS metadata 键值。
 * @param key: os-release 键名，如 NAME 或 VERSION_ID。
 * @param value: 接收使用 c_free() 释放的值副本。
 * @return 成功返回 0；键不存在返回 ENOENT；当前平台不支持返回 ENOTSUP。
 */
C_API int c_system_get_os_info (const char* key, char** value);

/**
 * @brief 查询 XDG 特殊用户目录。
 * @param name: DESKTOP、DOCUMENTS、DOWNLOAD、MUSIC、PICTURES、PUBLICSHARE、TEMPLATES 或 VIDEOS。
 * @param value: 接收使用 c_free() 释放的路径副本。
 * @return 成功返回 0；配置或目录不存在返回 ENOENT；不支持返回 ENOTSUP。
 */
C_API int c_system_get_user_special_dir (const char* name, char** value);

/** @brief 获取已设置的程序名副本，使用 c_free() 释放。 */
C_API int c_system_get_program_name (char** value);

/** @brief 设置程序名；函数复制输入，传入 NULL 清除当前值。 */
C_API int c_system_set_program_name (const char* name);

/** @brief 仅当程序名尚未设置时设置程序名；返回是否完成初始化。 */
C_API bool c_system_set_program_name_once (const char* name);

/** @brief 获取应用名副本，未单独设置时回退到程序名，使用 c_free() 释放。 */
C_API int c_system_get_application_name (char** value);

/** @brief 设置应用名；函数复制输入，传入 NULL 清除当前值。 */
C_API int c_system_set_application_name (const char* name);

/** @brief 按当前 PATH 查找程序并返回拥有型路径，使用 c_free() 释放。 */
C_API int c_system_find_program_in_path (const char* program, char** path);

C_END_EXTERN_C

#endif
