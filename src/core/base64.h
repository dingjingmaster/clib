#ifndef CLIB_BASE64_H
#define CLIB_BASE64_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 将二进制数据编码为标准 Base64 文本。
 * @param data: 输入数据；size 为 0 时可以为 NULL。
 * @param size: 输入字节数。
 * @param buffer: 接收 NUL 终止文本的缓冲区；capacity 为 0 时可以为 NULL。
 * @param capacity: 缓冲区总容量。
 * @param required: 接收不含结尾 NUL 的所需文本长度的位置。
 * @return 缓冲区足够时返回 0；容量不足、溢出或参数无效返回 -1 并设置 errno。
 */
C_API int c_base64_encode (const void* data, size_t size, char* buffer, size_t capacity, size_t* required);

/**
 * @brief 将标准 Base64 文本解码为二进制数据。
 * @param text: 输入 Base64 文本；size 为 0 时可以为 NULL。
 * @param size: 输入文本字节数，不包含隐含的 NUL。
 * @param buffer: 接收二进制数据的缓冲区；空结果时可以为 NULL。
 * @param capacity: 缓冲区总容量。
 * @param required: 接收所需二进制长度的位置。
 * @return 解码成功时返回 0；格式、容量、溢出或参数无效返回 -1 并设置 errno。
 * @note 只接受标准字母表、规范填充和不含空白的 Base64 文本。
 */
C_API int c_base64_decode (const char* text, size_t size, void* buffer, size_t capacity, size_t* required);

C_END_EXTERN_C

#endif
