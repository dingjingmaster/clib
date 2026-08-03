#ifndef CLIB_VARIANT_TYPE_H
#define CLIB_VARIANT_TYPE_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CVariantTypeSpec CVariantTypeSpec;

/** @brief 解析并复制一个 Variant 类型签名。 */
C_API CVariantTypeSpec* c_variant_type_spec_new (const char* signature);
/** @brief 复制类型签名对象。 */
C_API CVariantTypeSpec* c_variant_type_spec_copy (const CVariantTypeSpec* type);
/** @brief 释放类型签名对象。 */
C_API void c_variant_type_spec_free (CVariantTypeSpec* type);
/** @brief 获取规范签名借用字符串。 */
C_API const char* c_variant_type_spec_get_string (const CVariantTypeSpec* type);
C_API char*       c_variant_type_spec_dup_string (const CVariantTypeSpec* type);
/** @brief 判断完整字符串是否为合法的单一类型签名。 */
C_API bool c_variant_type_string_is_valid (const char* signature);
/** @brief 扫描一个类型签名，返回结束位置；limit 为 NULL 时扫描到 NUL。 */
C_API bool c_variant_type_string_scan (const char* signature, const char* limit, const char** end);
/** @brief 判断类型是否为 definite 类型。 */
C_API bool c_variant_type_spec_is_definite (const CVariantTypeSpec* type);
/** @brief 判断类型是否为基本类型。 */
C_API bool c_variant_type_spec_is_basic (const CVariantTypeSpec* type);
/** @brief 判断类型是否为 Maybe、Array、Tuple、dict-entry 或 Variant。 */
C_API bool c_variant_type_spec_is_maybe (const CVariantTypeSpec* type);
C_API bool c_variant_type_spec_is_array (const CVariantTypeSpec* type);
C_API bool c_variant_type_spec_is_tuple (const CVariantTypeSpec* type);
C_API bool c_variant_type_spec_is_dict_entry (const CVariantTypeSpec* type);
C_API bool c_variant_type_spec_is_variant (const CVariantTypeSpec* type);
/** @brief 判断类型是否为任意容器。 */
C_API bool c_variant_type_spec_is_container (const CVariantTypeSpec* type);
/** @brief 比较两个类型签名是否相同。 */
C_API bool c_variant_type_spec_equal (const CVariantTypeSpec* left, const CVariantTypeSpec* right);
/** @brief 返回稳定的当前进程内类型 hash。 */
C_API size_t c_variant_type_spec_hash (const CVariantTypeSpec* type);
/** @brief 判断 type 是否为 superType 的子类型。 */
C_API bool c_variant_type_spec_is_subtype_of (const CVariantTypeSpec* type, const CVariantTypeSpec* superType);

/** @brief 获取 Array 或 Maybe 的元素类型副本。 */
C_API CVariantTypeSpec* c_variant_type_spec_element (const CVariantTypeSpec* type);
/** @brief 获取 Tuple 或 dict-entry 的第一个成员类型副本。 */
C_API CVariantTypeSpec* c_variant_type_spec_first (const CVariantTypeSpec* type);
/** @brief 获取由 first 返回的 Tuple/dict-entry 成员的下一个类型副本。 */
C_API CVariantTypeSpec* c_variant_type_spec_next (const CVariantTypeSpec* type);
/** @brief 获取 Tuple/dict-entry 成员数量。 */
C_API size_t c_variant_type_spec_n_items (const CVariantTypeSpec* type);
/** @brief 获取 dict-entry key 类型副本。 */
C_API CVariantTypeSpec* c_variant_type_spec_key (const CVariantTypeSpec* type);
/** @brief 获取 dict-entry value 类型副本。 */
C_API CVariantTypeSpec* c_variant_type_spec_value (const CVariantTypeSpec* type);

/** @brief 构造 Array 类型签名对象。 */
C_API CVariantTypeSpec* c_variant_type_spec_new_array (const CVariantTypeSpec* element);
/** @brief 构造 Maybe 类型签名对象。 */
C_API CVariantTypeSpec* c_variant_type_spec_new_maybe (const CVariantTypeSpec* element);
/** @brief 构造 Tuple 类型签名对象；items 为 NULL 且 count 为 0 时构造空 Tuple。 */
C_API CVariantTypeSpec* c_variant_type_spec_new_tuple (const CVariantTypeSpec* const* items, size_t count);
/** @brief 构造 dict-entry 类型签名对象。 */
C_API CVariantTypeSpec* c_variant_type_spec_new_dict_entry (const CVariantTypeSpec* key, const CVariantTypeSpec* value);

C_END_EXTERN_C

#endif
