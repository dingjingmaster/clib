#ifndef CLIB_REF_STRING_H
#define CLIB_REF_STRING_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CRefString CRefString;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 复制 NUL 结尾字符串并创建引用字符串。
 * @param text: 需要复制的字符串，不可为 NULL。
 * @return 成功时返回新对象；失败时返回 NULL 并设置 errno。
 * @note 返回值由调用方拥有，使用 c_ref_string_unref() 释放。
 */
C_API CRefString* c_ref_string_new (const char* text);

/**
 * @brief 复制指定字节数并创建引用字符串。
 * @param text: 至少包含 length 个可读字节的数据，不可为 NULL。
 * @param length: 需要复制的字节数，可以包含内嵌 NUL。
 * @return 成功时返回新对象；失败时返回 NULL 并设置 errno。
 * @note 对象在复制内容后额外追加 NUL；length 不包含该终止符。
 */
C_API CRefString* c_ref_string_new_length (const char* text, size_t length);

/**
 * @brief 获取完整字节内容相同的活跃 intern 引用字符串。
 * @param text: 至少包含 length 个可读字节的数据，不可为 NULL。
 * @param length: 参与 intern 的完整字节数，可以包含内嵌 NUL。
 * @return 成功时返回新引用；失败时返回 NULL 并设置 errno。
 * @note 对象存活期间相同字节串返回同一实例；最后引用释放时从 intern 表移除。
 */
C_API CRefString* c_ref_string_intern (const char* text, size_t length);

/**
 * @brief 增加引用字符串的引用。
 * @param string: 有效对象，不可为 NULL。
 * @return string 的新共享引用。
 * @note 引用操作保证线程安全。
 */
C_API CRefString* c_ref_string_ref (CRefString* string);

/**
 * @brief 释放引用字符串的一个引用。
 * @param string: 有效对象，不可为 NULL。
 * @note 最后一个 intern 引用会同步从全局弱表移除。
 */
C_API void c_ref_string_unref (CRefString* string);

/**
 * @brief 获取引用字符串的 NUL 结尾数据。
 * @param string: 有效对象，不可为 NULL。
 * @return 由 string 持有的只读借用指针。
 * @note 返回值在任一 string 引用存活期间有效；内嵌 NUL 不改变完整长度。
 */
C_API const char* c_ref_string_data (const CRefString* string);

/**
 * @brief 获取引用字符串的完整字节长度。
 * @param string: 有效对象，不可为 NULL。
 * @return 不包含额外终止 NUL 的字节数。
 */
C_API size_t c_ref_string_length (const CRefString* string);

/**
 * @brief 判断两个引用字符串是否具有相同完整字节内容。
 * @param left: 左侧有效对象，不可为 NULL。
 * @param right: 右侧有效对象，不可为 NULL。
 * @return 长度和全部字节相同时返回 true，否则返回 false。
 */
C_API bool c_ref_string_equal (const CRefString* left, const CRefString* right);

C_END_EXTERN_C

#endif
