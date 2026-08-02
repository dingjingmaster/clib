#ifndef CLIB_VARIANT_H
#define CLIB_VARIANT_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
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
    C_VARIANT_TYPE_ARRAY
} CVariantType;

/** @brief 创建布尔 Variant。 */
C_API CVariant* c_variant_new_boolean (bool value);
/** @brief 创建双精度浮点 Variant。 */
C_API CVariant* c_variant_new_double (double value);
/** @brief 创建有符号 64 位 Variant。 */
C_API CVariant* c_variant_new_int64 (int64_t value);
/** @brief 创建无符号 64 位 Variant。 */
C_API CVariant* c_variant_new_uint64 (uint64_t value);
/** @brief 从 UTF-8 视图复制创建字符串 Variant。 */
C_API CVariant* c_variant_new_string (CStringView value);
/** @brief 创建拥有子值引用的 Tuple Variant。 */
C_API CVariant* c_variant_new_tuple (CVariant* const* children, size_t count);
/** @brief 创建要求子值类型一致的 Array Variant。 */
C_API CVariant* c_variant_new_array (CVariant* const* children, size_t count);
/** @brief 增加 Variant 引用。 */
C_API CVariant* c_variant_ref (CVariant* variant);
/** @brief 释放 Variant 引用。 */
C_API void c_variant_unref (CVariant* variant);
/** @brief 获取 Variant 类型。 */
C_API CVariantType c_variant_type (const CVariant* variant);
/** @brief 获取布尔值。 */
C_API int c_variant_get_boolean (const CVariant* variant, bool* value);
/** @brief 获取双精度浮点值。 */
C_API int c_variant_get_double (const CVariant* variant, double* value);
/** @brief 获取有符号 64 位值。 */
C_API int c_variant_get_int64 (const CVariant* variant, int64_t* value);
/** @brief 获取无符号 64 位值。 */
C_API int c_variant_get_uint64 (const CVariant* variant, uint64_t* value);
/** @brief 获取字符串借用视图。 */
C_API int c_variant_get_string (const CVariant* variant, CStringView* value);
/** @brief 获取 Tuple 子值数量。 */
C_API int c_variant_n_children (const CVariant* variant, size_t* count);
/** @brief 获取 Tuple 子值的新引用。 */
C_API int c_variant_get_child (const CVariant* variant, size_t index, CVariant** child);

C_END_EXTERN_C

#endif
