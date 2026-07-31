#ifndef CLIB_STRING_VIEW_H
#define CLIB_STRING_VIEW_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CStringView CStringView;
struct _CStringView
{
    const char* data;
    size_t      size;
};
/* NOLINTEND(bugprone-reserved-identifier) */

/**
 * @brief 从 NUL 终止字符串创建借用视图。
 * @param text: 有效的 NUL 终止字符串。
 * @return 覆盖 text 正文的视图；参数无效时返回空视图并设置 errno。
 * @note 返回值不拥有 text，且不包含结尾 NUL。
 */
C_API CStringView c_string_view_from_cstr (const char* text);

/**
 * @brief 从指定字节区域创建借用视图。
 * @param data: 字节区域；size 为 0 时可以为 NULL。
 * @param size: 区域字节数。
 * @return 覆盖指定区域的视图；参数无效时返回空视图并设置 errno。
 * @note 返回值不拥有 data，正文可以包含 NUL。
 */
C_API CStringView c_string_view_from_data (const char* data, size_t size);

/**
 * @brief 获取子视图。
 * @param view: 来源视图。
 * @param offset: 起始字节偏移。
 * @param size: 子视图字节数。
 * @param result: 接收子视图的位置。
 * @return 成功时返回 0；参数无效或越界时返回 -1 并设置 errno。
 * @note 失败时不修改 result。
 */
C_API int c_string_view_subview (CStringView view, size_t offset, size_t size, CStringView* result);

/**
 * @brief 比较两个视图的字节内容。
 * @param left: 左侧视图。
 * @param right: 右侧视图。
 * @return left 小于、等于或大于 right 时分别返回负数、0 或正数。
 */
C_API int c_string_view_compare (CStringView left, CStringView right);

/**
 * @brief 判断两个视图是否具有相同字节内容。
 * @param left: 左侧视图。
 * @param right: 右侧视图。
 * @return 内容相同返回 true，否则返回 false。
 */
C_API bool c_string_view_equal (CStringView left, CStringView right);

/**
 * @brief 从指定位置向后查找子视图。
 * @param view: 被搜索视图。
 * @param needle: 要查找的视图。
 * @param offset: 搜索起始字节偏移。
 * @return 首次匹配的偏移；未找到或参数无效时返回 SIZE_MAX。
 */
C_API size_t c_string_view_find (CStringView view, CStringView needle, size_t offset);

/**
 * @brief 从末尾向前查找子视图。
 * @param view: 被搜索视图。
 * @param needle: 要查找的视图。
 * @return 最后一次匹配的偏移；未找到或参数无效时返回 SIZE_MAX。
 */
C_API size_t c_string_view_rfind (CStringView view, CStringView needle);

/**
 * @brief 判断视图是否以指定字节序列开头。
 * @param view: 被检查视图。
 * @param prefix: 前缀。
 * @return 匹配返回 true，否则返回 false。
 */
C_API bool c_string_view_starts_with (CStringView view, CStringView prefix);

/**
 * @brief 判断视图是否以指定字节序列结尾。
 * @param view: 被检查视图。
 * @param suffix: 后缀。
 * @return 匹配返回 true，否则返回 false。
 */
C_API bool c_string_view_ends_with (CStringView view, CStringView suffix);

/**
 * @brief 去除两端 ASCII 空白并返回子视图。
 * @param view: 来源视图。
 * @return 去除空格、制表和 ASCII 换行控制符后的借用视图。
 */
C_API CStringView c_string_view_trim_ascii (CStringView view);

/**
 * @brief 将视图复制为 NUL 终止字符串。
 * @param view: 来源视图。
 * @return 成功时返回拥有型字符串；失败时返回 NULL 并设置 errno。
 * @note 使用 c_free() 或 free() 释放返回值。
 */
C_API char* c_string_view_to_cstr (CStringView view);

C_END_EXTERN_C

#endif
