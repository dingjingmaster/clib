#ifndef CLIB_KEY_FILE_H
#define CLIB_KEY_FILE_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CKeyFile CKeyFile;
/* NOLINTEND(bugprone-reserved-identifier) */

/** @brief 创建空的内存 Key File。 */
C_API CKeyFile* c_key_file_new (void);

/** @brief 释放 Key File。 */
C_API void c_key_file_free (CKeyFile* keyFile);

/**
 * @brief 从 UTF-8 文本加载组和键值。
 * @note 解析失败时保留原内容；注释和空行不会被序列化保留。
 */
C_API int c_key_file_load (CKeyFile* keyFile, CStringView data, size_t* errorOffset);

/** @brief 判断组是否存在。 */
C_API bool c_key_file_has_group (const CKeyFile* keyFile, CStringView group);

/** @brief 判断组中的键是否存在。 */
C_API bool c_key_file_has_key (const CKeyFile* keyFile, CStringView group, CStringView key);

/**
 * @brief 获取键值的拥有型副本。
 * @note 使用 c_free() 释放 value；找不到组或键时返回 -1 并设置 errno=ENOENT。
 */
C_API int c_key_file_get_string (const CKeyFile* keyFile, CStringView group, CStringView key, char** value);

/** @brief 获取严格的布尔值；接受 true/false、yes/no 和 1/0。 */
C_API int c_key_file_get_boolean (const CKeyFile* keyFile, CStringView group, CStringView key, bool* value);

/** @brief 获取严格的十进制 int64 值。 */
C_API int c_key_file_get_int64 (const CKeyFile* keyFile, CStringView group, CStringView key, int64_t* value);

/** @brief 新增或替换键值；不存在的组会自动创建。 */
C_API int c_key_file_set_string (CKeyFile* keyFile, CStringView group, CStringView key, CStringView value);

/** @brief 设置布尔值，序列化为 true 或 false。 */
C_API int c_key_file_set_boolean (CKeyFile* keyFile, CStringView group, CStringView key, bool value);

/** @brief 设置十进制 int64 值。 */
C_API int c_key_file_set_int64 (CKeyFile* keyFile, CStringView group, CStringView key, int64_t value);

/**
 * @brief 将内容序列化为 UTF-8 文本。
 * @note 使用 c_free() 释放 data；输出按首次出现的组和键顺序排列。
 */
C_API int c_key_file_to_data (const CKeyFile* keyFile, char** data, size_t* size);

C_END_EXTERN_C

#endif
