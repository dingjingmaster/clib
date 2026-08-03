#ifndef CLIB_VARIANT_BUILDER_H
#define CLIB_VARIANT_BUILDER_H

#include <clib/macro.h>
#include <clib/variant-type.h>
#include <clib/variant.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CVariantBuilder CVariantBuilder;

typedef enum
{
    C_VARIANT_BUILDER_TUPLE,
    C_VARIANT_BUILDER_ARRAY,
    C_VARIANT_BUILDER_DICT_ENTRY,
    C_VARIANT_BUILDER_DICTIONARY,
    C_VARIANT_BUILDER_FIXED_ARRAY
} CVariantBuilderType;

/** @brief 创建 Tuple 或同质 Array Builder。 */
C_API CVariantBuilder* c_variant_builder_new (CVariantBuilderType type);
C_API CVariantBuilder* c_variant_builder_new_typed (CVariantBuilderType type, CVariantType elementType);
C_API CVariantBuilder* c_variant_builder_new_dictionary (CVariantType keyType, CVariantType valueType);
/** @brief 按完整类型签名创建 Builder；复杂空容器的 end 需要至少一个子值。 */
C_API CVariantBuilder* c_variant_builder_new_signature (const char* signature);
/** @brief 释放 Builder 及其暂存子值引用。 */
C_API void c_variant_builder_free (CVariantBuilder* builder);
/** @brief 添加一个子值引用；Array Builder 要求类型一致。 */
C_API int c_variant_builder_add (CVariantBuilder* builder, CVariant* value);
/** @brief 结束构建并返回新的不可变 Variant；Builder 可继续复用。 */
C_API CVariant* c_variant_builder_end (CVariantBuilder* builder);

C_END_EXTERN_C

#endif
