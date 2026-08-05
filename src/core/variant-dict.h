#ifndef CLIB_VARIANT_DICT_H
#define CLIB_VARIANT_DICT_H

#include <clib/macro.h>
#include <clib/string-view.h>
#include <clib/variant.h>

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CVariantDict CVariantDict;

/** @brief 创建空的字符串键 Variant 字典；fromDictionary 可为 NULL。 */
C_API CVariantDict* c_variant_dict_new (const CVariant* fromDictionary);
/** @brief 释放字典及其键和值引用。 */
C_API void c_variant_dict_free (CVariantDict* dict);
/** @brief 判断字符串键是否存在。 */
C_API bool c_variant_dict_contains (const CVariantDict* dict, CStringView key);
/** @brief 插入或替换值；字典持有一个新引用。 */
C_API int c_variant_dict_insert (CVariantDict* dict, CStringView key, CVariant* value);
C_API int c_variant_dict_insert_value (CVariantDict* dict, CStringView key, CVariant* value);
C_API int c_variant_dict_insert_format (CVariantDict* dict, CStringView key, const char* format, ...);
C_API int c_variant_dict_insert_va (CVariantDict* dict, CStringView key, const char* format, va_list* arguments);
/** @brief 查找值并返回一个新引用；找不到时返回 -1/ENOENT。 */
C_API int c_variant_dict_lookup (const CVariantDict* dict, CStringView key, CVariant** value);
C_API int c_variant_dict_lookup_format (const CVariantDict* dict, CStringView key, const char* format, ...);
C_API int c_variant_dict_lookup_va (const CVariantDict* dict, CStringView key, const char* format, va_list* arguments);
/** @brief 删除键；存在时返回 true。 */
C_API bool c_variant_dict_remove (CVariantDict* dict, CStringView key);
/** @brief 清空字典。 */
C_API void c_variant_dict_clear (CVariantDict* dict);
/** @brief 结束构建并返回新的 Dictionary Variant；成功后字典变为空。 */
C_API CVariant* c_variant_dict_end (CVariantDict* dict);

C_END_EXTERN_C

#endif
