#ifndef CLIB_CHECKSUM_H
#define CLIB_CHECKSUM_H

#include <clib/macro.h>

#include <stddef.h>

#define C_SHA256_DIGEST_SIZE 32

C_BEGIN_EXTERN_C

/**
 * @brief 计算输入数据的 SHA-256 摘要。
 * @param data: 输入数据；size 为 0 时可以为 NULL。
 * @param size: 输入字节数。
 * @param digest: 接收 C_SHA256_DIGEST_SIZE 个摘要字节的位置。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 * @note 输出按标准 SHA-256 大端字节序提供；函数不会分配内存。
 */
C_API int c_checksum_sha256 (const void* data, size_t size, unsigned char* digest);

/**
 * @brief 计算 HMAC-SHA-256 摘要。
 * @param key: HMAC 密钥；keySize 为 0 时可以为 NULL。
 * @param keySize: 密钥字节数。
 * @param data: 输入数据；size 为 0 时可以为 NULL。
 * @param size: 输入字节数。
 * @param digest: 接收 C_SHA256_DIGEST_SIZE 个摘要字节的位置。
 * @return 成功返回 0；参数无效或输入长度溢出返回 -1 并设置 errno。
 * @note 函数不分配内存；超过 SHA-256 长度编码范围的输入返回 EOVERFLOW。
 */
C_API int c_checksum_hmac_sha256 (const void* key, size_t keySize, const void* data, size_t size,
                                  unsigned char* digest);

C_END_EXTERN_C

#endif
