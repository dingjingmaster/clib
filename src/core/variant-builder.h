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
/** @brief 在当前 Builder 上打开一个 Tuple 或同质 Array 子 Builder。 */
C_API int c_variant_builder_open (CVariantBuilder* builder, CVariantBuilderType type);
/** @brief 在当前 Builder 上打开一个带元素类型的 DictEntry 或 FixedArray 子 Builder。 */
C_API int c_variant_builder_open_typed (CVariantBuilder* builder, CVariantBuilderType type, CVariantType elementType);
/** @brief 关闭最近打开的子 Builder，并将其结果加入父 Builder。 */
C_API int c_variant_builder_close (CVariantBuilder* builder);
/** @brief 释放 Builder 及其暂存子值引用。 */
C_API void c_variant_builder_free (CVariantBuilder* builder);
/** @brief 添加一个子值引用；Array Builder 要求类型一致。 */
C_API int c_variant_builder_add (CVariantBuilder* builder, CVariant* value);
/** @brief 添加一个子值引用；GLib add_value 命名兼容入口。 */
C_API int c_variant_builder_add_value (CVariantBuilder* builder, CVariant* value);
/** @brief 按 Variant format 创建子值并添加到 Builder。 */
C_API int c_variant_builder_add_format (CVariantBuilder* builder, const char* format, ...);
/** @brief 按 printf 风格生成 canonical Variant 文本，解析后添加到 Builder。 */
C_API int c_variant_builder_add_parsed (CVariantBuilder* builder, const char* format, ...);
/** @brief 结束构建并返回新的不可变 Variant；Builder 可继续复用。 */
C_API CVariant* c_variant_builder_end (CVariantBuilder* builder);

C_END_EXTERN_C

#endif
