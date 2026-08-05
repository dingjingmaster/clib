#ifndef CLIB_CHARSET_H
#define CLIB_CHARSET_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 内置字符集编码。
 */
typedef enum
{
    C_CHARSET_ASCII,
    C_CHARSET_ISO_8859_1,
    C_CHARSET_UTF8,
    C_CHARSET_UTF16LE,
    C_CHARSET_UTF16BE,
    C_CHARSET_UTF32LE,
    C_CHARSET_UTF32BE,
    C_CHARSET_WINDOWS_1252,
    C_CHARSET_WINDOWS_1251,
    C_CHARSET_ISO_8859_15,
    C_CHARSET_ISO_8859_2,
    C_CHARSET_ISO_8859_5,
    C_CHARSET_ISO_8859_7,
    C_CHARSET_ISO_8859_9
} CCharsetEncoding;

/**
 * @brief 在内置字符集之间转换字节视图。
 * @param text: 完整的源字节视图。
 * @param from: 源字符集；支持 ASCII、ISO-8859-1/2/5/7/9/15、UTF-8、UTF-16LE/BE、UTF-32LE/BE、Windows-1251 和
 * Windows-1252。
 * @param to: 目标字符集；支持 ASCII、ISO-8859-1/2/5/7/9/15、UTF-8、UTF-16LE/BE、UTF-32LE/BE、Windows-1251 和
 * Windows-1252。
 * @param buffer: 接收目标字节的位置；required 为 0 时可以为 NULL。
 * @param capacity: 目标缓冲区容量。
 * @param required: 接收所需目标字节数的位置，不可为 NULL。
 * @return 成功返回 0；参数无效、输入序列无效、目标无法表示码点或容量不足时返回 -1 并设置 errno。
 * @note 容量不足时仍会写入 required；输入和输出不应重叠。
 */
C_API int c_charset_convert (CStringView text, CCharsetEncoding from, CCharsetEncoding to, char* buffer,
                             size_t capacity, size_t* required);
/**
 * @brief 在字符集转换失败时报告源字节错误偏移。
 * @param errorOffset: 接收首个 EILSEQ 源字节偏移的位置；其他错误不修改该值。
 */
C_API int c_charset_convert_with_error (CStringView text, CCharsetEncoding from, CCharsetEncoding to, char* buffer,
                                        size_t capacity, size_t* required, size_t* errorOffset);
/** @brief 转换时将非法输入或目标不可表示码点替换为指定 Unicode replacement code point。 */
C_API int c_charset_convert_with_fallback (CStringView text, CCharsetEncoding from, CCharsetEncoding to, char* buffer,
                                           size_t capacity, size_t* required, uint32_t replacement);

C_END_EXTERN_C

#endif
