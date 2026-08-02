#ifndef CLIB_VARIANT_TYPE_H
#define CLIB_VARIANT_TYPE_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef struct _CVariantTypeSpec CVariantTypeSpec;

/** @brief 解析并复制 Variant 类型签名；当前支持 b/d/x/t/s、数组和 Tuple。 */
C_API CVariantTypeSpec* c_variant_type_spec_new (const char* signature);
/** @brief 释放类型签名对象。 */
C_API void c_variant_type_spec_free (CVariantTypeSpec* type);
/** @brief 获取规范签名借用字符串。 */
C_API const char* c_variant_type_spec_get_string (const CVariantTypeSpec* type);
/** @brief 判断类型是否为数组或 Tuple 容器。 */
C_API bool c_variant_type_spec_is_container (const CVariantTypeSpec* type);
/** @brief 比较两个类型签名是否相同。 */
C_API bool c_variant_type_spec_equal (const CVariantTypeSpec* left, const CVariantTypeSpec* right);

C_END_EXTERN_C

#endif
