#ifndef CLIB_BOOKMARK_FILE_H
#define CLIB_BOOKMARK_FILE_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CBookmarkFile CBookmarkFile;
/* NOLINTEND(bugprone-reserved-identifier) */

/** @brief 创建空的内存 Bookmark 文件。 */
C_API CBookmarkFile* c_bookmark_file_new (void);
/** @brief 释放 Bookmark 文件。 */
C_API void c_bookmark_file_free (CBookmarkFile* bookmark);
/** @brief 从 UTF-8 XBEL 子集加载 Bookmark；失败时保留原对象。 */
C_API int c_bookmark_file_load (CBookmarkFile* bookmark, CStringView data, size_t* errorOffset);
/** @brief 序列化为 UTF-8 XBEL 文本，输出使用 c_free() 释放。 */
C_API int c_bookmark_file_to_data (const CBookmarkFile* bookmark, char** data, size_t* size);
/** @brief 新增 URI 项；重复 URI 不重复添加。 */
C_API int c_bookmark_file_add_item (CBookmarkFile* bookmark, CStringView uri);
/** @brief 判断 URI 项是否存在。 */
C_API bool c_bookmark_file_has_item (const CBookmarkFile* bookmark, CStringView uri);
/** @brief 获取 Bookmark 条目数量。 */
C_API size_t c_bookmark_file_size (const CBookmarkFile* bookmark);
/**
 * @brief 获取 URI 快照；结果使用 c_strv_free() 释放。
 * @note 结果按文件中的条目顺序返回；失败时不修改输出参数。
 */
C_API int c_bookmark_file_get_uris (const CBookmarkFile* bookmark, char*** values, size_t* count);
/** @brief 设置 URI 项标题，不存在时自动创建。 */
C_API int c_bookmark_file_set_title (CBookmarkFile* bookmark, CStringView uri, CStringView title);
/** @brief 获取标题副本，使用 c_free() 释放。 */
C_API int c_bookmark_file_get_title (const CBookmarkFile* bookmark, CStringView uri, char** title);
/** @brief 设置 URI 项描述，不存在时自动创建。 */
C_API int c_bookmark_file_set_description (CBookmarkFile* bookmark, CStringView uri, CStringView description);
/** @brief 获取描述副本，使用 c_free() 释放。 */
C_API int c_bookmark_file_get_description (const CBookmarkFile* bookmark, CStringView uri, char** description);

C_END_EXTERN_C

#endif
