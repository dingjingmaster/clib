#ifndef CLIB_CHECKSUM_H
#define CLIB_CHECKSUM_H

#include <clib/macro.h>

#include <stddef.h>
#include <stdint.h>

#define C_SHA256_DIGEST_SIZE 32
#define C_SHA1_DIGEST_SIZE 20
#define C_MD5_DIGEST_SIZE 16
#define C_SHA384_DIGEST_SIZE 48
#define C_SHA512_DIGEST_SIZE 64
#define C_CRC32_DIGEST_SIZE 4

C_BEGIN_EXTERN_C

/**
 * @brief 计算输入数据的 SHA-1 摘要。
 * @note SHA-1 仅用于兼容已有格式或协议，不适用于新的安全设计。
 */
C_API int c_checksum_sha1 (const void* data, size_t size, unsigned char* digest);
/** @brief 计算 MD5 摘要；仅用于兼容已有格式或协议。 */
C_API int c_checksum_md5 (const void* data, size_t size, unsigned char* digest);
/** @brief 计算 SHA-384 摘要。 */
C_API int c_checksum_sha384 (const void* data, size_t size, unsigned char* digest);
/** @brief 计算 SHA-512 摘要。 */
C_API int c_checksum_sha512 (const void* data, size_t size, unsigned char* digest);
/** @brief 计算标准 IEEE CRC32；输出按大端字节序写入四字节 digest。 */
C_API int c_checksum_crc32 (const void* data, size_t size, unsigned char* digest);

typedef struct _CChecksumHmac CChecksumHmac;
typedef struct _CChecksumSha1 CChecksumSha1;
typedef struct _CChecksum     CChecksum;

/** @brief 可复用摘要上下文支持的算法。 */
typedef enum
{
    C_CHECKSUM_MD5,
    C_CHECKSUM_SHA1,
    C_CHECKSUM_SHA256,
    C_CHECKSUM_SHA384,
    C_CHECKSUM_SHA512,
    C_CHECKSUM_CRC32
} CChecksumType;

/** @brief 返回算法输出的摘要字节数；非法算法返回 0。 */
C_API size_t c_checksum_get_digest_size (CChecksumType type);
/** @brief 创建通用可复用摘要上下文。 */
C_API CChecksum* c_checksum_new (CChecksumType type);
/** @brief 向通用摘要上下文追加数据。 */
C_API int c_checksum_update (CChecksum* context, const void* data, size_t size);
/** @brief 获取当前摘要；可重复调用而不改变上下文。 */
C_API int c_checksum_final (const CChecksum* context, unsigned char* digest);
/** @brief 获取当前摘要的小写十六进制文本；required 不含结尾 NUL。 */
C_API int c_checksum_final_hex (const CChecksum* context, char* buffer, size_t capacity, size_t* required);
/** @brief 获取当前摘要的小写十六进制拥有型字符串；结果使用 c_free() 释放。 */
C_API int c_checksum_get_string (const CChecksum* context, char** value);
/** @brief 清空消息并保留算法类型。 */
C_API int c_checksum_reset (CChecksum* context);
/** @brief 深复制通用摘要上下文。 */
C_API CChecksum* c_checksum_copy (const CChecksum* context);
/** @brief 释放通用摘要上下文。 */
C_API void c_checksum_free (CChecksum* context);

/**
 * @brief 计算输入数据的 SHA-256 摘要。
 * @param data: 输入数据；size 为 0 时可以为 NULL。
 * @param size: 输入字节数。
 * @param digest: 接收 C_SHA256_DIGEST_SIZE 个摘要字节的位置。
 * @return 成功返回 0；参数无效返回 -1 并设置 errno。
 * @note 输出按标准 SHA-256 大端字节序提供；函数不会分配内存。
 */
C_API int c_checksum_sha256 (const void* data, size_t size, unsigned char* digest);

/** @brief 创建可复用的 SHA-1 上下文；SHA-1 仅用于兼容已有格式或协议。 */
C_API CChecksumSha1* c_checksum_sha1_new (void);
/** @brief 向 SHA-1 上下文追加数据。 */
C_API int c_checksum_sha1_update (CChecksumSha1* context, const void* data, size_t size);
/** @brief 获取当前 SHA-1 摘要；可重复调用而不改变上下文。 */
C_API int c_checksum_sha1_final (const CChecksumSha1* context, unsigned char* digest);
/** @brief 清空 SHA-1 消息并保留上下文。 */
C_API int c_checksum_sha1_reset (CChecksumSha1* context);
/** @brief 复制 SHA-1 上下文。 */
C_API CChecksumSha1* c_checksum_sha1_copy (const CChecksumSha1* context);
/** @brief 释放 SHA-1 上下文。 */
C_API void c_checksum_sha1_free (CChecksumSha1* context);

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
