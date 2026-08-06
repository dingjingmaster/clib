#ifndef CLIB_KEY_FILE_H
#define CLIB_KEY_FILE_H

#include <clib/bytes.h>
#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CKeyFile CKeyFile;

typedef enum
{
    C_KEY_FILE_ERROR_NONE,
    C_KEY_FILE_ERROR_INVALID,
    C_KEY_FILE_ERROR_NOT_FOUND,
    C_KEY_FILE_ERROR_PARSE,
    C_KEY_FILE_ERROR_RANGE,
    C_KEY_FILE_ERROR_IO,
    C_KEY_FILE_ERROR_NOMEM
} CKeyFileError;

C_API CKeyFileError c_key_file_error_from_errno (int error);
/* NOLINTEND(bugprone-reserved-identifier) */

/** @brief 创建空的内存 Key File。 */
C_API CKeyFile* c_key_file_new (void);
/** 增加 Key File 引用。 */
C_API CKeyFile* c_key_file_ref (CKeyFile* keyFile);
/** @brief 设置列表分隔符；默认是分号，不能使用 NUL 或反斜杠。 */
C_API int c_key_file_set_list_separator (CKeyFile* keyFile, char separator);

/** @brief 释放 Key File。 */
C_API void c_key_file_free (CKeyFile* keyFile);
/** 释放 Key File 一个引用。 */
C_API void c_key_file_unref (CKeyFile* keyFile);

/**
 * @brief 从 UTF-8 文本加载组和键值。
 * @note 解析失败时保留原内容；未修改时保留原始文本，修改后保留已关联的组/键注释。
 */
C_API int c_key_file_load (CKeyFile* keyFile, CStringView data, size_t* errorOffset);
/** @brief GLib 兼容命名入口，语义等同于 c_key_file_load()。 */
C_API int c_key_file_load_from_data (CKeyFile* keyFile, CStringView data, size_t* errorOffset);
/** 从不可变字节对象加载 UTF-8 Key File；不接管 bytes 引用。 */
C_API int c_key_file_load_from_bytes (CKeyFile* keyFile, const CBytes* bytes, size_t* errorOffset);
/** 按目录顺序查找并加载文件；成功时可返回命中的完整路径。 */
C_API int c_key_file_load_from_dirs (CKeyFile* keyFile, const char* file, const char* const* directories,
                                     size_t directoryCount, char** fullPath, size_t* errorOffset);
/** 按用户和系统数据目录搜索并加载文件。 */
C_API int c_key_file_load_from_data_dirs (CKeyFile* keyFile, const char* file, char** fullPath, size_t* errorOffset);
/** 从文件读取 UTF-8 Key File；失败时保持原对象不变。 */
C_API int c_key_file_load_from_file (CKeyFile* keyFile, const char* path, size_t* errorOffset);

/** @brief 判断组是否存在。 */
C_API bool c_key_file_has_group (const CKeyFile* keyFile, CStringView group);

/** @brief 判断组中的键是否存在。 */
C_API bool c_key_file_has_key (const CKeyFile* keyFile, CStringView group, CStringView key);

/** @brief 删除组中的键；不存在时返回 -1 并设置 errno=ENOENT。 */
C_API int c_key_file_remove_key (CKeyFile* keyFile, CStringView group, CStringView key);
/** @brief 删除整个组；不存在时返回 -1 并设置 errno=ENOENT。 */
C_API int c_key_file_remove_group (CKeyFile* keyFile, CStringView group);

/** @brief 获取组名称快照；结果使用 c_strv_free() 释放。 */
C_API int c_key_file_get_groups (const CKeyFile* keyFile, char*** values, size_t* count);
/** @brief 获取首个组名称副本；空文件返回 ENOENT。 */
C_API int c_key_file_get_start_group (const CKeyFile* keyFile, char** value);

/** @brief 获取组内键名称快照；结果使用 c_strv_free() 释放。 */
C_API int c_key_file_get_keys (const CKeyFile* keyFile, CStringView group, char*** values, size_t* count);

/**
 * @brief 获取键值的拥有型副本。
 * @note 使用 c_free() 释放 value；找不到组或键时返回 -1 并设置 errno=ENOENT。
 */
C_API int c_key_file_get_string (const CKeyFile* keyFile, CStringView group, CStringView key, char** value);
/** @brief 获取原始键值副本；语义等同于 get_string。 */
C_API int c_key_file_get_value (const CKeyFile* keyFile, CStringView group, CStringView key, char** value);

/** @brief 获取 locale 专属字符串；优先读取 key[locale]，locale 为 C 或不存在翻译时回退到基础 key。 */
C_API int c_key_file_get_locale_string (const CKeyFile* keyFile, CStringView group, CStringView key, CStringView locale,
                                        char** value);
/** @brief 获取实际命中的 locale；基础 key 回退时返回 C。 */
C_API int c_key_file_get_locale_for_key (const CKeyFile* keyFile, CStringView group, CStringView key,
                                         CStringView locale, char** result);

/** @brief 获取严格的布尔值；接受 true/false、yes/no 和 1/0。 */
C_API int c_key_file_get_boolean (const CKeyFile* keyFile, CStringView group, CStringView key, bool* value);

/** @brief 获取严格的十进制 int64 值。 */
C_API int c_key_file_get_int64 (const CKeyFile* keyFile, CStringView group, CStringView key, int64_t* value);
/** @brief 获取严格的十进制 int32 值。 */
C_API int c_key_file_get_int32 (const CKeyFile* keyFile, CStringView group, CStringView key, int32_t* value);
/** @brief 获取严格的十进制 integer 值；语义等同于 int32。 */
C_API int c_key_file_get_integer (const CKeyFile* keyFile, CStringView group, CStringView key, int32_t* value);
/** @brief 获取严格的十进制 uint64 值。 */
C_API int c_key_file_get_uint64 (const CKeyFile* keyFile, CStringView group, CStringView key, uint64_t* value);

/** @brief 获取严格的 C locale double 值；失败时不修改 value。 */
C_API int c_key_file_get_double (const CKeyFile* keyFile, CStringView group, CStringView key, double* value);

/**
 * @brief 获取分号分隔的字符串列表。
 * @note 支持反斜杠转义分号和反斜杠；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。
 *       失败时不修改 values 和 count。
 */
C_API int c_key_file_get_string_list (const CKeyFile* keyFile, CStringView group, CStringView key, char*** values,
                                      size_t* count);
/** @brief 获取 locale 回退后的字符串列表；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。 */
C_API int c_key_file_get_locale_string_list (const CKeyFile* keyFile, CStringView group, CStringView key,
                                             CStringView locale, char*** values, size_t* count);
/** @brief 获取分号分隔的严格布尔列表；count 可为 NULL，结果使用 c_free() 释放。 */
C_API int c_key_file_get_boolean_list (const CKeyFile* keyFile, CStringView group, CStringView key, bool** values,
                                       size_t* count);
/** @brief 获取分号分隔的严格 C locale double 列表；count 可为 NULL，结果使用 c_free() 释放。 */
C_API int c_key_file_get_double_list (const CKeyFile* keyFile, CStringView group, CStringView key, double** values,
                                      size_t* count);
/** @brief 获取分号分隔的严格 int64 列表；count 可为 NULL，结果使用 c_free() 释放。 */
C_API int c_key_file_get_int64_list (const CKeyFile* keyFile, CStringView group, CStringView key, int64_t** values,
                                     size_t* count);
/** @brief 获取分号分隔的严格 int32 列表；count 可为 NULL，结果使用 c_free() 释放。 */
C_API int c_key_file_get_int32_list (const CKeyFile* keyFile, CStringView group, CStringView key, int32_t** values,
                                     size_t* count);
/** @brief 获取严格的 integer 列表；语义等同于 int32 列表，count 可为 NULL。 */
C_API int c_key_file_get_integer_list (const CKeyFile* keyFile, CStringView group, CStringView key, int32_t** values,
                                       size_t* count);
/** @brief 获取分号分隔的严格 uint64 列表；count 可为 NULL，结果使用 c_free() 释放。 */
C_API int c_key_file_get_uint64_list (const CKeyFile* keyFile, CStringView group, CStringView key, uint64_t** values,
                                      size_t* count);

/** @brief 新增或替换键值；不存在的组会自动创建。 */
C_API int c_key_file_set_string (CKeyFile* keyFile, CStringView group, CStringView key, CStringView value);
/** @brief 设置原始键值；语义等同于 set_string。 */
C_API int c_key_file_set_value (CKeyFile* keyFile, CStringView group, CStringView key, CStringView value);

/** @brief 设置 locale 专属字符串；locale 为 C 时写入基础 key，否则序列化键名为 key[locale]。 */
C_API int c_key_file_set_locale_string (CKeyFile* keyFile, CStringView group, CStringView key, CStringView locale,
                                        CStringView value);

/** @brief 设置布尔值，序列化为 true 或 false。 */
C_API int c_key_file_set_boolean (CKeyFile* keyFile, CStringView group, CStringView key, bool value);

/** @brief 设置十进制 int64 值。 */
C_API int c_key_file_set_int64 (CKeyFile* keyFile, CStringView group, CStringView key, int64_t value);
/** @brief 设置十进制 int32 值。 */
C_API int c_key_file_set_int32 (CKeyFile* keyFile, CStringView group, CStringView key, int32_t value);
/** @brief 设置十进制 integer 值；语义等同于 int32。 */
C_API int c_key_file_set_integer (CKeyFile* keyFile, CStringView group, CStringView key, int32_t value);
/** @brief 设置十进制 uint64 值。 */
C_API int c_key_file_set_uint64 (CKeyFile* keyFile, CStringView group, CStringView key, uint64_t value);

/** @brief 设置 C locale double 值，文本格式支持 round-trip。 */
C_API int c_key_file_set_double (CKeyFile* keyFile, CStringView group, CStringView key, double value);

/**
 * @brief 设置分号分隔的字符串列表。
 * @note 分号和反斜杠会分别编码为 \; 和 \\；count 为 0 时写入空列表。
 */
C_API int c_key_file_set_string_list (CKeyFile* keyFile, CStringView group, CStringView key, const char* const* values,
                                      size_t count);
/** @brief 设置 locale 专属字符串列表；locale 为 C 时写入基础 key，否则序列化键名为 key[locale]。 */
C_API int c_key_file_set_locale_string_list (CKeyFile* keyFile, CStringView group, CStringView key, CStringView locale,
                                             const char* const* values, size_t count);
/** @brief 设置分号分隔的布尔列表，序列化为 true/false。 */
C_API int c_key_file_set_boolean_list (CKeyFile* keyFile, CStringView group, CStringView key, const bool* values,
                                       size_t count);
/** @brief 设置分号分隔的 C locale double 列表。 */
C_API int c_key_file_set_double_list (CKeyFile* keyFile, CStringView group, CStringView key, const double* values,
                                      size_t count);
/** @brief 设置分号分隔的十进制 int64 列表。 */
C_API int c_key_file_set_int64_list (CKeyFile* keyFile, CStringView group, CStringView key, const int64_t* values,
                                     size_t count);
/** @brief 设置分号分隔的十进制 int32 列表。 */
C_API int c_key_file_set_int32_list (CKeyFile* keyFile, CStringView group, CStringView key, const int32_t* values,
                                     size_t count);
/** @brief 设置严格的 integer 列表；语义等同于 int32 列表。 */
C_API int c_key_file_set_integer_list (CKeyFile* keyFile, CStringView group, CStringView key, const int32_t* values,
                                       size_t count);
/** @brief 设置分号分隔的十进制 uint64 列表。 */
C_API int c_key_file_set_uint64_list (CKeyFile* keyFile, CStringView group, CStringView key, const uint64_t* values,
                                      size_t count);

/** @brief 设置组或键注释；key 为空时设置组注释。 */
C_API int c_key_file_set_comment (CKeyFile* keyFile, CStringView group, CStringView key, CStringView comment);
/** @brief 获取组或键注释副本；结果使用 c_free() 释放。 */
C_API int c_key_file_get_comment (const CKeyFile* keyFile, CStringView group, CStringView key, char** comment);
/** @brief 删除组或键注释。 */
C_API int c_key_file_remove_comment (CKeyFile* keyFile, CStringView group, CStringView key);

/**
 * @brief 将内容序列化为 UTF-8 文本。
 * @note 使用 c_free() 释放 data；输出按首次出现的组和键顺序排列。
 */
C_API int c_key_file_to_data (const CKeyFile* keyFile, char** data, size_t* size);
/** 以原子替换方式保存 UTF-8 Key File。 */
C_API int c_key_file_save_to_file (const CKeyFile* keyFile, const char* path);

C_END_EXTERN_C

#endif
