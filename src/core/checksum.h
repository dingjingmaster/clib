#ifndef CLIB_CHECKSUM_H
#define CLIB_CHECKSUM_H

#include <clib/macro.h>

#include <stddef.h>

#define C_SHA256_DIGEST_SIZE 32

C_BEGIN_EXTERN_C

typedef struct _CChecksumHmac CChecksumHmac;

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
/** @brief 创建可复用的 HMAC-SHA-256 上下文。 */
C_API CChecksumHmac* c_checksum_hmac_new (const void* key, size_t keySize);
/** @brief 向 HMAC 上下文追加数据。 */
C_API int c_checksum_hmac_update (CChecksumHmac* context, const void* data, size_t size);
/** @brief 获取当前 HMAC 摘要；可重复调用而不改变上下文。 */
C_API int c_checksum_hmac_final (const CChecksumHmac* context, unsigned char* digest);
/** @brief 保留密钥并清空当前消息，准备开始下一次 HMAC。 */
C_API int c_checksum_hmac_reset (CChecksumHmac* context);
/** @brief 复制当前 HMAC 上下文；结果使用 c_checksum_hmac_free() 释放。 */
C_API CChecksumHmac* c_checksum_hmac_copy (const CChecksumHmac* context);
/** @brief 释放 HMAC 上下文。 */
C_API void c_checksum_hmac_free (CChecksumHmac* context);

C_END_EXTERN_C

#endif
