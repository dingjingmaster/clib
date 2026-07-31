#ifndef CLIB_STRING_H
#define CLIB_STRING_H

#include <clib/bytes.h>
#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CString CString;
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 从 NUL 终止文本创建动态字符串。
 * @param text: 初始文本；NULL 表示空字符串。
 * @return 新字符串；失败时返回 NULL 并设置 errno。
 * @note 使用 c_string_free() 释放返回值。
 */
C_API CString* c_string_new (const char* text);

/**
 * @brief 从指定字节创建动态字符串。
 * @param data: 初始字节；size 为 0 时可以为 NULL。
 * @param size: 正文字节数。
 * @return 新字符串；失败时返回 NULL 并设置 errno。
 * @note 复制 data，正文可以包含 NUL。
 */
C_API CString* c_string_new_length (const char* data, size_t size);

/**
 * @brief 接管 libc 兼容的 NUL 终止缓冲区。
 * @param data: 需要接管的缓冲区，不可为 NULL。
 * @param size: 不包含结尾 NUL 的正文字节数。
 * @return 新字符串；失败时返回 NULL 并设置 errno。
 * @note 仅成功时接管 data；data[size] 必须为 NUL。
 */
C_API CString* c_string_new_take (char* data, size_t size);

/**
 * @brief 创建具有指定初始容量的空字符串。
 * @param capacity: 正文容量，不包含结尾 NUL。
 * @return 新字符串；失败时返回 NULL 并设置 errno。
 * @note 使用 c_string_free() 释放返回值。
 */
C_API CString* c_string_new_capacity (size_t capacity);

/**
 * @brief 深复制动态字符串。
 * @param string: 有效字符串。
 * @return 拥有型副本；失败时返回 NULL 并设置 errno。
 */
C_API CString* c_string_copy (const CString* string);

/**
 * @brief 释放动态字符串。
 * @param string: 字符串，可以为 NULL。
 */
C_API void c_string_free (CString* string);

/**
 * @brief 消费字符串并返回 libc 兼容缓冲区。
 * @param string: 有效字符串。
 * @param data: 接收拥有型缓冲区的位置。
 * @param size: 接收正文字节数的位置。
 * @return 成功时返回 0；参数无效时返回 -1 并设置 errno。
 * @note 仅成功时消费 string；使用 c_free() 或 free() 释放 *data。
 */
C_API int c_string_free_to_data (CString* string, char** data, size_t* size);

/**
 * @brief 消费字符串并把正文交给不可变字节对象。
 * @param string: 有效字符串。
 * @return 新 CBytes；失败时返回 NULL，string 仍有效。
 * @note 成功时消费 string；使用 c_bytes_unref() 释放返回值。
 */
C_API CBytes* c_string_free_to_bytes (CString* string);

/**
 * @brief 获取只读正文。
 * @param string: 有效字符串。
 * @return 借用的 NUL 终止缓冲区。
 */
C_API const char* c_string_data (const CString* string);

/**
 * @brief 获取正文字节数。
 * @param string: 有效字符串。
 * @return 不包含结尾 NUL 的字节数。
 */
C_API size_t c_string_size (const CString* string);

/**
 * @brief 获取正文容量。
 * @param string: 有效字符串。
 * @return 不包含结尾 NUL 的容量。
 */
C_API size_t c_string_capacity (const CString* string);

/**
 * @brief 获取正文借用视图。
 * @param string: 有效字符串。
 * @return 不包含结尾 NUL 的视图。
 */
C_API CStringView c_string_view (const CString* string);

/**
 * @brief 确保字符串至少具有指定正文容量。
 * @param string: 有效字符串。
 * @param capacity: 所需最小容量。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 失败时字符串保持不变。
 */
C_API int c_string_reserve (CString* string, size_t capacity);

/**
 * @brief 调整正文字节数。
 * @param string: 有效字符串。
 * @param size: 新字节数。
 * @return 成功时返回 0；失败时返回 -1 并设置 errno。
 * @note 增长部分填充 NUL；失败时字符串保持不变。
 */
C_API int c_string_resize (CString* string, size_t size);

/**
 * @brief 清空字符串但保留容量。
 * @param string: 有效字符串。
 */
C_API void c_string_clear (CString* string);

/**
 * @brief 赋值 NUL 终止文本。
 * @param string: 有效字符串。
 * @param text: 来源文本。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_assign (CString* string, const char* text);

/**
 * @brief 赋值指定字节。
 * @param string: 有效字符串。
 * @param data: 来源字节。
 * @param size: 字节数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_assign_length (CString* string, const char* data, size_t size);

/**
 * @brief 追加文本。
 * @param string: 有效字符串。
 * @param text: 来源文本。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_append (CString* string, const char* text);

/**
 * @brief 追加指定字节。
 * @param string: 有效字符串。
 * @param data: 来源字节。
 * @param size: 字节数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_append_length (CString* string, const char* data, size_t size);

/**
 * @brief 追加一个字节。
 * @param string: 有效字符串。
 * @param value: 字节值。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_append_char (CString* string, char value);

/**
 * @brief 前置文本。
 * @param string: 有效字符串。
 * @param text: 来源文本。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_prepend (CString* string, const char* text);

/**
 * @brief 前置指定字节。
 * @param string: 有效字符串。
 * @param data: 来源字节。
 * @param size: 字节数。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_prepend_length (CString* string, const char* data, size_t size);

/**
 * @brief 插入文本。
 * @param string: 有效字符串。
 * @param offset: 字节偏移。
 * @param text: 来源文本。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_insert (CString* string, size_t offset, const char* text);

/**
 * @brief 插入指定字节。
 * @param string: 有效字符串。
 * @param offset: 字节偏移。
 * @param data: 来源字节。
 * @param size: 字节数。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 支持 data 指向 string 自身正文；失败时字符串保持不变。
 */
C_API int c_string_insert_length (CString* string, size_t offset, const char* data, size_t size);

/**
 * @brief 插入一个字节。
 * @param string: 有效字符串。
 * @param offset: 字节偏移。
 * @param value: 字节值。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_insert_char (CString* string, size_t offset, char value);

/**
 * @brief 删除指定字节范围。
 * @param string: 有效字符串。
 * @param offset: 起始字节偏移。
 * @param size: 删除字节数。
 * @return 成功返回 0；越界返回 -1 并设置 errno。
 */
C_API int c_string_erase (CString* string, size_t offset, size_t size);

/**
 * @brief 从指定位置覆盖文本。
 * @param string: 有效字符串。
 * @param offset: 字节偏移。
 * @param text: 来源文本。
 * @return 成功返回 0，失败返回 -1。
 */
C_API int c_string_overwrite (CString* string, size_t offset, const char* text);

/**
 * @brief 从指定位置覆盖字节。
 * @param string: 有效字符串。
 * @param offset: 字节偏移。
 * @param data: 来源字节。
 * @param size: 字节数。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 */
C_API int c_string_overwrite_length (CString* string, size_t offset, const char* data, size_t size);

/**
 * @brief 替换匹配的字节序列。
 * @param string: 有效字符串。
 * @param find: 查找值。
 * @param replacement: 替换值。
 * @param limit: 最大替换次数；0 表示不限制。
 * @param replacements: 接收实际替换次数的位置。
 * @return 成功返回 0；失败返回 -1 并设置 errno。
 * @note 失败时字符串和 replacements 保持不变。
 */
C_API int c_string_replace (CString* string, CStringView find, CStringView replacement, size_t limit,
                            size_t* replacements);

/**
 * @brief 判断两个动态字符串内容是否相同。
 * @param left: 左值。
 * @param right: 右值。
 * @return 相同返回 true。
 */
C_API bool c_string_equal (const CString* left, const CString* right);

/**
 * @brief 比较两个动态字符串。
 * @param left: 左值。
 * @param right: 右值。
 * @return 负数、0 或正数。
 */
C_API int c_string_compare (const CString* left, const CString* right);

/**
 * @brief 计算动态字符串哈希。
 * @param string: 有效字符串。
 * @return 基于全部正文的哈希码。
 */
C_API size_t c_string_hash (const CString* string);

/**
 * @brief 将 ASCII 字母转为小写。
 * @param string: 有效字符串。
 * @return 成功返回 0，参数无效返回 -1。
 */
C_API int c_string_ascii_lower (CString* string);

/**
 * @brief 将 ASCII 字母转为大写。
 * @param string: 有效字符串。
 * @return 成功返回 0，参数无效返回 -1。
 */
C_API int c_string_ascii_upper (CString* string);

C_END_EXTERN_C

#endif
