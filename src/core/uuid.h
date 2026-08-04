#ifndef CLIB_UUID_H
#define CLIB_UUID_H

#include <clib/macro.h>
#include <clib/random.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>

#define C_UUID_SIZE 16
#define C_UUID_STRING_SIZE 37

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CUuid CUuid;
struct _CUuid
{
    unsigned char bytes[C_UUID_SIZE];
};
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 解析规范 UUID 文本。
 * @param text: 36 字节的 8-4-4-4-12 十六进制文本视图。
 * @param uuid: 接收 UUID 的位置，不可为 NULL。
 * @return 成功返回 0；格式或参数无效返回 -1 并设置 errno。
 */
C_API int c_uuid_parse (CStringView text, CUuid* uuid);

/**
 * @brief 格式化 UUID 文本。
 * @param uuid: 有效 UUID，不可为 NULL。
 * @param buffer: 接收 36 字节文本和结尾 NUL 的缓冲区。
 * @param capacity: 缓冲区容量，至少为 C_UUID_STRING_SIZE。
 * @return 成功返回 0；容量不足或参数无效返回 -1 并设置 errno。
 */
C_API int c_uuid_format (const CUuid* uuid, char* buffer, size_t capacity);

/**
 * @brief 判断 UUID 是否为全零 nil 值。
 * @param uuid: 有效 UUID，不可为 NULL。
 * @param result: 接收判断结果的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 */
C_API int c_uuid_is_nil (const CUuid* uuid, bool* result);

/**
 * @brief 判断两个 UUID 是否具有相同内容。
 * @param left: 左侧 UUID，不可为 NULL。
 * @param right: 右侧 UUID，不可为 NULL。
 * @return 内容相同时返回 true；参数无效时返回 false 并设置 errno。
 */
C_API bool c_uuid_equal (const CUuid* left, const CUuid* right);

/**
 * @brief 按 16 字节无符号字典序比较两个 UUID。
 * @param left: 左侧 UUID，不可为 NULL。
 * @param right: 右侧 UUID，不可为 NULL。
 * @return left 小于、等于或大于 right 时分别返回负数、0 或正数；参数无效时返回 0 并设置 errno。
 */
C_API int c_uuid_compare (const CUuid* left, const CUuid* right);

/**
 * @brief 计算 UUID 内容哈希值。
 * @param uuid: 有效 UUID，不可为 NULL。
 * @return 基于全部 16 字节内容的哈希值；参数无效时返回 0 并设置 errno。
 */
C_API size_t c_uuid_hash (const CUuid* uuid);

/**
 * @brief 使用调用方提供的伪随机生成器生成 UUID v4。
 * @param random: 有效 CRandom，不可为 NULL。
 * @param uuid: 接收 UUID 的位置，不可为 NULL。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 * @note 生成结果的安全性完全取决于 random；CRandom 本身不具备密码学安全性。
 */
C_API int c_uuid_generate_v4 (CRandom* random, CUuid* uuid);

C_END_EXTERN_C

#endif
