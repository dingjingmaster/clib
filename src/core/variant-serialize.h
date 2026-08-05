#ifndef CLIB_VARIANT_SERIALIZE_H
#define CLIB_VARIANT_SERIALIZE_H

#include <clib/macro.h>
#include <clib/string.h>
#include <clib/string-view.h>
#include <clib/variant.h>

#include <stdarg.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 将 Variant 编码为 canonical 文本。
 * @param variant: 有效 Variant。
 * @param data: 接收 clib 分配的文本数据。
 * @param size: 接收文本字节数，不包含结尾 NUL。
 * @return 成功返回 0；参数无效或分配失败返回 -1。
 * @note 成功返回的 data 使用 c_free() 释放。
 */
C_API int c_variant_to_text (const CVariant* variant, char** data, size_t* size);
C_API int c_variant_print (const CVariant* variant, char** data, size_t* size);
C_API CString* c_variant_print_string (const CVariant* variant, CString* string);
C_API CVariant* c_variant_new_parsed (const char* format, ...);
C_API CVariant* c_variant_new_parsed_va (const char* format, va_list* arguments);

/**
 * @brief 从 canonical 文本创建 Variant。
 * @param data: 文本数据视图。
 * @param errorOffset: 可选错误字节偏移。
 * @return 成功返回新 Variant；输入非法或分配失败返回 NULL。
 */
C_API CVariant* c_variant_from_text (CStringView data, size_t* errorOffset);
C_API CVariant* c_variant_parse_text (CStringView data, size_t* errorOffset);
C_API CVariant* c_variant_parse_text_typed (CVariantType expectedType, CStringView data, size_t* errorOffset);

/**
 * @brief 将 Variant 编码为 canonical 二进制。
 * @param variant: 有效 Variant。
 * @param data: 接收 clib 分配的二进制数据。
 * @param size: 接收二进制字节数。
 * @return 成功返回 0；参数无效或分配失败返回 -1。
 * @note 成功返回的 data 使用 c_free() 释放。
 */
C_API int c_variant_to_binary (const CVariant* variant, unsigned char** data, size_t* size);

/**
 * @brief 从 canonical 二进制创建 Variant。
 * @param data: 二进制数据视图。
 * @param errorOffset: 可选错误字节偏移。
 * @return 成功返回新 Variant；输入非法或分配失败返回 NULL。
 */
C_API CVariant* c_variant_from_binary (CStringView data, size_t* errorOffset);
C_API CVariant* c_variant_new_from_data (CStringView data, size_t* errorOffset);
C_API int       c_variant_dup_data (const CVariant* variant, unsigned char** data, size_t* size);
C_API int       c_variant_get_size (const CVariant* variant, size_t* size);

C_END_EXTERN_C

#endif
