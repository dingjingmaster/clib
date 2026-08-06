#ifndef CLIB_BOOKMARK_FILE_H
#define CLIB_BOOKMARK_FILE_H

#include <clib/date-time.h>
#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CBookmarkFile CBookmarkFile;

typedef enum
{
    C_BOOKMARK_FILE_ERROR_NONE,
    C_BOOKMARK_FILE_ERROR_INVALID,
    C_BOOKMARK_FILE_ERROR_NOT_FOUND,
    C_BOOKMARK_FILE_ERROR_PARSE,
    C_BOOKMARK_FILE_ERROR_RANGE,
    C_BOOKMARK_FILE_ERROR_IO,
    C_BOOKMARK_FILE_ERROR_NOMEM
} CBookmarkFileError;

C_API CBookmarkFileError c_bookmark_file_error_from_errno (int error);
/* NOLINTEND(bugprone-reserved-identifier) */

/** @brief 创建空的内存 Bookmark 文件。 */
C_API CBookmarkFile* c_bookmark_file_new (void);
/** @brief 深复制 Bookmark 文件；结果使用 c_bookmark_file_free() 释放。 */
C_API CBookmarkFile* c_bookmark_file_copy (const CBookmarkFile* bookmark);
/** @brief 释放 Bookmark 文件。 */
C_API void c_bookmark_file_free (CBookmarkFile* bookmark);
/** @brief 从 UTF-8 XBEL 子集加载 Bookmark；失败时保留原对象。 */
C_API int c_bookmark_file_load (CBookmarkFile* bookmark, CStringView data, size_t* errorOffset);
/** @brief GLib 兼容命名入口，语义等同于 c_bookmark_file_load()。 */
C_API int c_bookmark_file_load_from_data (CBookmarkFile* bookmark, CStringView data, size_t* errorOffset);
/** 从文件读取 UTF-8 XBEL；失败时保持原对象不变。 */
C_API int c_bookmark_file_load_from_file (CBookmarkFile* bookmark, const char* path, size_t* errorOffset);
/** 按用户和系统数据目录搜索并加载 XBEL 文件。 */
C_API int c_bookmark_file_load_from_data_dirs (CBookmarkFile* bookmark, const char* file, char** fullPath,
                                               size_t* errorOffset);
/** @brief 序列化为 UTF-8 XBEL 文本，输出使用 c_free() 释放。 */
C_API int c_bookmark_file_to_data (const CBookmarkFile* bookmark, char** data, size_t* size);
/** 以原子替换方式保存 UTF-8 XBEL。 */
C_API int c_bookmark_file_save_to_file (const CBookmarkFile* bookmark, const char* path);
/** @brief GLib 兼容命名入口，语义等同于 c_bookmark_file_save_to_file()。 */
C_API int c_bookmark_file_to_file (const CBookmarkFile* bookmark, const char* path);
/** @brief 新增 URI 项；重复 URI 不重复添加。 */
C_API int c_bookmark_file_add_item (CBookmarkFile* bookmark, CStringView uri);
/** @brief 判断 URI 项是否存在。 */
C_API bool c_bookmark_file_has_item (const CBookmarkFile* bookmark, CStringView uri);
/** @brief 获取 Bookmark 条目数量。 */
C_API size_t c_bookmark_file_size (const CBookmarkFile* bookmark);
/** @brief 获取 Bookmark 条目数量；GLib 兼容命名入口。 */
C_API size_t c_bookmark_file_get_size (const CBookmarkFile* bookmark);
/**
 * @brief 获取 URI 快照；count 可为 NULL，结果使用 c_strv_free() 或 c_strfreev() 释放。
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
/** @brief 设置 URI 项 MIME 类型；空值清除。 */
C_API int c_bookmark_file_set_mime_type (CBookmarkFile* bookmark, CStringView uri, CStringView mimeType);
/** @brief 获取 URI 项 MIME 类型副本；未设置返回 ENOENT。 */
C_API int c_bookmark_file_get_mime_type (const CBookmarkFile* bookmark, CStringView uri, char** mimeType);
/** @brief 设置 URI 项图标 href 和 MIME 类型；空 href 清除图标。 */
C_API int c_bookmark_file_set_icon (CBookmarkFile* bookmark, CStringView uri, CStringView href, CStringView mimeType);
/** @brief 获取 URI 项图标 href 和 MIME 类型副本；未设置返回 ENOENT。 */
C_API int c_bookmark_file_get_icon (const CBookmarkFile* bookmark, CStringView uri, char** href, char** mimeType);
/** @brief 设置 URI 项应用信息；重复应用名更新原记录，count 为 0 时删除应用记录。 */
C_API int c_bookmark_file_set_app_info (CBookmarkFile* bookmark, CStringView uri, CStringView name, CStringView exec,
                                        unsigned count, int64_t stamp);
/** @brief 获取 URI 项应用信息副本。 */
C_API int c_bookmark_file_get_app_info (const CBookmarkFile* bookmark, CStringView uri, CStringView name, char** exec,
                                        unsigned* count, int64_t* stamp);
/** @brief 设置 URI 项应用信息；GLib 当前命名入口，count 为 0 时删除应用记录。 */
C_API int c_bookmark_file_set_application_info (CBookmarkFile* bookmark, CStringView uri, CStringView name,
                                                CStringView exec, unsigned count, int64_t stamp);
/** @brief 获取 URI 项应用信息；GLib 当前命名入口。 */
C_API int c_bookmark_file_get_application_info (const CBookmarkFile* bookmark, CStringView uri, CStringView name,
                                                char** exec, unsigned* count, int64_t* stamp);
/** @brief 使用 DateTime 的 Unix 秒字段设置 URI 项应用信息时间。 */
C_API int c_bookmark_file_set_application_info_date_time (CBookmarkFile* bookmark, CStringView uri, CStringView name,
                                                          CStringView exec, unsigned count, const CDateTime* stamp);
/** @brief 获取 URI 项应用信息并按 UTC Unix 秒构造 DateTime 时间。 */
C_API int c_bookmark_file_get_application_info_date_time (const CBookmarkFile* bookmark, CStringView uri,
                                                          CStringView name, char** exec, unsigned* count,
                                                          CDateTime* stamp);
/** @brief 添加一次 URI 项应用访问记录；已有记录递增 count 并刷新 stamp，空 name/exec 使用当前应用名和程序名默认值。 */
C_API int c_bookmark_file_add_application (CBookmarkFile* bookmark, CStringView uri, CStringView name,
                                           CStringView exec);
/** @brief 判断 URI 项是否记录指定应用。 */
C_API bool c_bookmark_file_has_application (const CBookmarkFile* bookmark, CStringView uri, CStringView name);
/** @brief 获取 URI 项应用名快照；结果使用 c_strv_free() 释放。 */
C_API int c_bookmark_file_get_applications (const CBookmarkFile* bookmark, CStringView uri, char*** values,
                                            size_t* count);
/** @brief 删除 URI 项指定应用。 */
C_API int c_bookmark_file_remove_application (CBookmarkFile* bookmark, CStringView uri, CStringView name);
/** @brief 添加 URI 项分组；重复分组不重复添加。 */
C_API int c_bookmark_file_add_group (CBookmarkFile* bookmark, CStringView uri, CStringView group);
/** @brief 一次性替换 URI 项分组；count 为 0 时清空分组。 */
C_API int c_bookmark_file_set_groups (CBookmarkFile* bookmark, CStringView uri, const char* const* groups,
                                      size_t count);
/** @brief 判断 URI 项是否属于指定分组。 */
C_API bool c_bookmark_file_has_group (const CBookmarkFile* bookmark, CStringView uri, CStringView group);
/** @brief 获取 URI 项分组快照；结果使用 c_strv_free() 释放。 */
C_API int c_bookmark_file_get_groups (const CBookmarkFile* bookmark, CStringView uri, char*** values, size_t* count);
/** @brief 删除 URI 项指定分组。 */
C_API int c_bookmark_file_remove_group (CBookmarkFile* bookmark, CStringView uri, CStringView group);
/** @brief 设置 URI 项 private 标志。 */
C_API int c_bookmark_file_set_private (CBookmarkFile* bookmark, CStringView uri, bool value);
/** @brief 获取 URI 项 private 标志。 */
C_API int c_bookmark_file_get_private (const CBookmarkFile* bookmark, CStringView uri, bool* value);
/** @brief 设置 URI 项 private 标志；GLib 兼容命名入口。 */
C_API int c_bookmark_file_set_is_private (CBookmarkFile* bookmark, CStringView uri, bool value);
/** @brief 获取 URI 项 private 标志；GLib 兼容命名入口。 */
C_API int c_bookmark_file_get_is_private (const CBookmarkFile* bookmark, CStringView uri, bool* value);
/** @brief 删除 URI 项。 */
C_API int c_bookmark_file_remove_item (CBookmarkFile* bookmark, CStringView uri);
/** @brief 将 URI 项移动到新 URI；目标已存在时返回 EEXIST。 */
C_API int c_bookmark_file_move_item (CBookmarkFile* bookmark, CStringView uri, CStringView newUri);
/** @brief 设置 URI 项 Unix 秒时间字段。 */
C_API int c_bookmark_file_set_added (CBookmarkFile* bookmark, CStringView uri, int64_t value);
C_API int c_bookmark_file_set_modified (CBookmarkFile* bookmark, CStringView uri, int64_t value);
C_API int c_bookmark_file_set_visited (CBookmarkFile* bookmark, CStringView uri, int64_t value);
/** @brief 获取 URI 项 Unix 秒时间字段。 */
C_API int c_bookmark_file_get_added (const CBookmarkFile* bookmark, CStringView uri, int64_t* value);
C_API int c_bookmark_file_get_modified (const CBookmarkFile* bookmark, CStringView uri, int64_t* value);
C_API int c_bookmark_file_get_visited (const CBookmarkFile* bookmark, CStringView uri, int64_t* value);
/** @brief 使用 DateTime 的 Unix 秒字段设置时间；Bookmark 格式按秒保存。 */
C_API int c_bookmark_file_set_added_date_time (CBookmarkFile* bookmark, CStringView uri, const CDateTime* value);
C_API int c_bookmark_file_set_modified_date_time (CBookmarkFile* bookmark, CStringView uri, const CDateTime* value);
C_API int c_bookmark_file_set_visited_date_time (CBookmarkFile* bookmark, CStringView uri, const CDateTime* value);
/** @brief 读取按 UTC Unix 秒构造的 DateTime。 */
C_API int c_bookmark_file_get_added_date_time (const CBookmarkFile* bookmark, CStringView uri, CDateTime* value);
C_API int c_bookmark_file_get_modified_date_time (const CBookmarkFile* bookmark, CStringView uri, CDateTime* value);
C_API int c_bookmark_file_get_visited_date_time (const CBookmarkFile* bookmark, CStringView uri, CDateTime* value);

C_END_EXTERN_C

#endif
