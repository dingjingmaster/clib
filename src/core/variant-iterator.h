#ifndef CLIB_VARIANT_ITERATOR_H
#define CLIB_VARIANT_ITERATOR_H

#include <clib/macro.h>
#include <clib/variant.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CVariantIterator CVariantIterator;

/**
 * @brief 创建复合 Variant 的迭代器。
 * @param variant: Tuple 或 Array Variant。
 * @return 新迭代器；参数无效或分配失败时返回 NULL 并设置 errno。
 */
C_API CVariantIterator* c_variant_iterator_new (const CVariant* variant);
/** @brief 初始化一个新迭代器并写入输出指针；调用方用 c_variant_iterator_free() 释放。 */
C_API int c_variant_iterator_init (CVariantIterator** iterator, const CVariant* variant);
/** @brief 复制迭代器及其当前位置。 */
C_API CVariantIterator* c_variant_iterator_copy (const CVariantIterator* iterator);

/**
 * @brief 释放迭代器。
 * @param iterator: 迭代器，可以为 NULL。
 */
C_API void c_variant_iterator_free (CVariantIterator* iterator);
/** @brief 获取迭代器中的子值总数。 */
C_API size_t c_variant_iterator_n_children (const CVariantIterator* iterator);

/**
 * @brief 顺序取得下一个子值。
 * @param iterator: 有效迭代器。
 * @param child: 可选的新引用输出；到达末尾时保持不变。
 * @param hasChild: 非空输出，表示本次是否取得子值。
 * @return 成功或到达末尾返回 0；参数无效或内部引用失败返回 -1。
 */
C_API int c_variant_iterator_next (CVariantIterator* iterator, CVariant** child, bool* hasChild);
C_API CVariant* c_variant_iterator_next_value (CVariantIterator* iterator);
C_API int c_variant_iterator_next_format (CVariantIterator* iterator, const char* format, bool* hasChild, ...);
C_API int c_variant_iterator_loop (CVariantIterator* iterator, const char* format, bool* hasChild, ...);

C_END_EXTERN_C

#endif
