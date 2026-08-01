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

C_END_EXTERN_C

#endif
