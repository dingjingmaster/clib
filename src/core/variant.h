#ifndef CLIB_VARIANT_H
#define CLIB_VARIANT_H

#include <clib/macro.h>
#include <clib/bytes.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CVariant CVariant;

typedef enum
{
    C_VARIANT_TYPE_INVALID,
    C_VARIANT_TYPE_BOOLEAN,
    C_VARIANT_TYPE_DOUBLE,
    C_VARIANT_TYPE_INT64,
    C_VARIANT_TYPE_UINT64,
    C_VARIANT_TYPE_STRING,
    C_VARIANT_TYPE_TUPLE,
    C_VARIANT_TYPE_ARRAY,
    C_VARIANT_TYPE_BYTE,
    C_VARIANT_TYPE_INT16,
    C_VARIANT_TYPE_UINT16,
    C_VARIANT_TYPE_INT32,
    C_VARIANT_TYPE_UINT32,
    C_VARIANT_TYPE_HANDLE,
    C_VARIANT_TYPE_OBJECT_PATH,
    C_VARIANT_TYPE_SIGNATURE,
    C_VARIANT_TYPE_MAYBE,
    C_VARIANT_TYPE_VARIANT,
    C_VARIANT_TYPE_DICT_ENTRY,
    C_VARIANT_TYPE_DICTIONARY,
    C_VARIANT_TYPE_FIXED_ARRAY
} CVariantType;

typedef enum
{
    C_VARIANT_CLASS_INVALID = 0,
    C_VARIANT_CLASS_BOOLEAN = 'b',
    C_VARIANT_CLASS_BYTE = 'y',
    C_VARIANT_CLASS_INT16 = 'n',
    C_VARIANT_CLASS_UINT16 = 'q',
    C_VARIANT_CLASS_INT32 = 'i',
    C_VARIANT_CLASS_UINT32 = 'u',
    C_VARIANT_CLASS_INT64 = 'x',
    C_VARIANT_CLASS_UINT64 = 't',
    C_VARIANT_CLASS_HANDLE = 'h',
    C_VARIANT_CLASS_DOUBLE = 'd',
    C_VARIANT_CLASS_STRING = 's',
    C_VARIANT_CLASS_OBJECT_PATH = 'o',
    C_VARIANT_CLASS_SIGNATURE = 'g',
    C_VARIANT_CLASS_VARIANT = 'v',
    C_VARIANT_CLASS_MAYBE = 'm',
    C_VARIANT_CLASS_ARRAY = 'a',
    C_VARIANT_CLASS_TUPLE = '(',
    C_VARIANT_CLASS_DICT_ENTRY = '{'
} CVariantClass;

/** @brief 创建布尔 Variant。 */
C_API CVariant* c_variant_new_boolean (bool value);
/** @brief 创建双精度浮点 Variant。 */
C_API CVariant* c_variant_new_double (double value);
/** @brief 创建有符号 64 位 Variant。 */
C_API CVariant* c_variant_new_int64 (int64_t value);
/** @brief 创建无符号 64 位 Variant。 */
C_API CVariant* c_variant_new_uint64 (uint64_t value);
C_API CVariant* c_variant_new_byte (uint8_t value);
C_API CVariant* c_variant_new_int16 (int16_t value);
C_API CVariant* c_variant_new_uint16 (uint16_t value);
C_API CVariant* c_variant_new_int32 (int32_t value);
C_API CVariant* c_variant_new_uint32 (uint32_t value);
C_API CVariant* c_variant_new_handle (int32_t value);
/** @brief 从 UTF-8 视图复制创建字符串 Variant。 */
C_API CVariant* c_variant_new_string (CStringView value);
C_API CVariant* c_variant_new_object_path (CStringView value);
C_API CVariant* c_variant_new_signature (CStringView value);
C_API CVariant* c_variant_new_bytestring (CStringView value);
C_API CVariant* c_variant_new_string_array (const char* const* values, size_t count);
C_API CVariant* c_variant_new_object_path_array (const char* const* values, size_t count);
C_API CVariant* c_variant_new_signature_array (const char* const* values, size_t count);
C_API CVariant* c_variant_new_format (const char* format, ...);
C_API CVariant* c_variant_new_va (const char* format, va_list* arguments);
C_API CVariant* c_variant_new_maybe (CVariant* child);
C_API CVariant* c_variant_new_maybe_empty (CVariantType childType);
C_API CVariant* c_variant_new_variant (CVariant* child);
C_API CVariant* c_variant_new_dict_entry (CVariant* key, CVariant* value);
C_API CVariant* c_variant_new_dictionary (CVariant* const* entries, size_t count);
C_API CVariant* c_variant_new_empty_dictionary (CVariantType keyType, CVariantType valueType);
C_API CVariant* c_variant_new_fixed_array (CVariant* const* children, size_t count, CVariantType elementType);
/** @brief 创建拥有子值引用的 Tuple Variant。 */
C_API CVariant* c_variant_new_tuple (CVariant* const* children, size_t count);
/** @brief 创建要求子值类型一致的 Array Variant。 */
C_API CVariant* c_variant_new_array (CVariant* const* children, size_t count);
/** @brief 增加 Variant 引用。 */
C_API CVariant* c_variant_ref (CVariant* variant);
C_API CVariant* c_variant_ref_sink (CVariant* variant);
C_API CVariant* c_variant_take_ref (CVariant* variant);
/** @brief 释放 Variant 引用。 */
C_API void c_variant_unref (CVariant* variant);
/** @brief 获取 Variant 类型。 */
C_API CVariantType c_variant_type (const CVariant* variant);
C_API CVariantClass c_variant_classify (const CVariant* variant);
/** @brief 返回递归类型签名副本；使用 c_free() 释放。 */
C_API char* c_variant_dup_type_signature (const CVariant* variant);
/** @brief 判断 Variant 是否为容器类型。 */
C_API bool c_variant_is_container (const CVariant* variant);
/** @brief 判断 Variant 的完整类型签名是否与 signature 相同。 */
C_API bool c_variant_is_of_type (const CVariant* variant, const char* signature);
C_API bool c_variant_check_format_string (const CVariant* variant, const char* format, bool copyOnly);
/** @brief 获取布尔值。 */
C_API int c_variant_get_boolean (const CVariant* variant, bool* value);
/** @brief 获取双精度浮点值。 */
C_API int c_variant_get_double (const CVariant* variant, double* value);
/** @brief 获取有符号 64 位值。 */
C_API int c_variant_get_int64 (const CVariant* variant, int64_t* value);
/** @brief 获取无符号 64 位值。 */
C_API int c_variant_get_uint64 (const CVariant* variant, uint64_t* value);
C_API int c_variant_get_byte (const CVariant* variant, uint8_t* value);
C_API int c_variant_get_int16 (const CVariant* variant, int16_t* value);
C_API int c_variant_get_uint16 (const CVariant* variant, uint16_t* value);
C_API int c_variant_get_int32 (const CVariant* variant, int32_t* value);
C_API int c_variant_get_uint32 (const CVariant* variant, uint32_t* value);
C_API int c_variant_get_handle (const CVariant* variant, int32_t* value);
C_API int c_variant_get_format (const CVariant* variant, const char* format, ...);
C_API int c_variant_get_va (const CVariant* variant, const char* format, va_list* arguments);
/** @brief 获取字符串借用视图。 */
C_API int c_variant_get_string (const CVariant* variant, CStringView* value);
C_API int c_variant_get_object_path (const CVariant* variant, CStringView* value);
C_API int c_variant_get_signature (const CVariant* variant, CStringView* value);
C_API int c_variant_dup_string (const CVariant* variant, char** value, size_t* size);
C_API int c_variant_dup_object_path (const CVariant* variant, char** value, size_t* size);
C_API int c_variant_dup_signature (const CVariant* variant, char** value, size_t* size);
C_API int c_variant_dup_bytestring (const CVariant* variant, unsigned char** data, size_t* size);
C_API int c_variant_dup_string_array (const CVariant* variant, char*** values, size_t* count);
C_API int c_variant_dup_object_path_array (const CVariant* variant, char*** values, size_t* count);
C_API int c_variant_dup_signature_array (const CVariant* variant, char*** values, size_t* count);
C_API int c_variant_dup_children (const CVariant* variant, CVariant*** children, size_t* count);
C_API int c_variant_get_maybe (const CVariant* variant, CVariant** child);
C_API int c_variant_get_maybe_child_type (const CVariant* variant, CVariantType* childType);
C_API int c_variant_get_variant (const CVariant* variant, CVariant** child);
C_API int c_variant_get_dict_entry (const CVariant* variant, CVariant** key, CVariant** value);
C_API int c_variant_get_dictionary_types (const CVariant* variant, CVariantType* keyType, CVariantType* valueType);
C_API int c_variant_get_fixed_array_element_type (const CVariant* variant, CVariantType* elementType);
/** 获取普通 Array 的元素类型。 */
C_API int      c_variant_get_array_element_type (const CVariant* variant, CVariantType* elementType);
C_API int      c_variant_dictionary_lookup (const CVariant* variant, const CVariant* key, CVariant** value);
C_API CVariant* c_variant_lookup_value (const CVariant* variant, CStringView key, const char* expectedType);
C_API bool     c_variant_lookup (const CVariant* variant, CStringView key, const char* format, ...);
C_API int      c_variant_lookup_va (const CVariant* variant, CStringView key, const char* format, va_list* arguments);
C_API bool     c_variant_is_normal_form (const CVariant* variant);
/** @brief 返回普通形式的独立引用；普通值直接增加引用，重复字典键保留首次出现的条目。 */
C_API CVariant* c_variant_get_normal_form (const CVariant* variant);
C_API bool     c_variant_equal (const CVariant* left, const CVariant* right);
C_API uint64_t c_variant_hash (const CVariant* variant);
C_API int      c_variant_compare (const CVariant* left, const CVariant* right, int* result);
/** @brief 获取 Tuple 子值数量。 */
C_API int c_variant_n_children (const CVariant* variant, size_t* count);
/** @brief 获取 Tuple 子值的新引用。 */
C_API int c_variant_get_child (const CVariant* variant, size_t index, CVariant** child);
/** @brief 获取容器指定子值的类型。 */
C_API int c_variant_get_child_type (const CVariant* variant, size_t index, CVariantType* childType);
C_API int         c_variant_get_size (const CVariant* variant, size_t* size);
C_API const void* c_variant_get_data (CVariant* variant);
C_API int         c_variant_store (CVariant* variant, void* data, size_t capacity);
C_API int         c_variant_dup_data (const CVariant* variant, unsigned char** data, size_t* size);
C_API int         c_variant_get_data_as_bytes (CVariant* variant, CBytes** bytes);
C_API CVariant*   c_variant_new_from_data (CStringView data, size_t* errorOffset);
C_API CVariant*   c_variant_new_from_bytes (CBytes* bytes, size_t* errorOffset);
C_API CVariant*   c_variant_byteswap (const CVariant* variant);

C_END_EXTERN_C

#endif
