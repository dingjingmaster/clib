#ifndef CLIB_MO_H
#define CLIB_MO_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct _CMoCatalog CMoCatalog;

/** @brief 创建空的 GNU MO 目录。 */
C_API CMoCatalog* c_mo_catalog_new (void);
/** @brief 释放 MO 目录。 */
C_API void c_mo_catalog_free (CMoCatalog* catalog);
/** @brief 从内存中的 GNU MO 字节加载目录；失败时保留原目录。 */
C_API int c_mo_catalog_load (CMoCatalog* catalog, CStringView data, size_t* errorOffset);
/** 从文件读取 GNU MO 目录；失败时保留原目录。 */
C_API int c_mo_catalog_load_from_file (CMoCatalog* catalog, const char* path, size_t* errorOffset);
/** 按 locale/domain/LC_MESSAGES/domain.mo 约定搜索并加载目录；不修改进程 locale。 */
C_API int c_mo_catalog_load_domain (CMoCatalog* catalog, const char* localeDir, const char* locale, const char* domain,
                                    size_t* errorOffset);
/** @brief 查询单数翻译；未命中时返回 msgid 副本。 */
C_API int c_mo_catalog_translate (const CMoCatalog* catalog, CStringView msgid, char** translation);
/** 按 GNU gettext context 查询翻译；未命中时返回 msgid 副本。 */
C_API int c_mo_catalog_translate_context (const CMoCatalog* catalog, CStringView context, CStringView msgid,
                                          char** translation);
/** @brief 按 n 选择 GNU MO 双形式翻译；未命中时返回对应 msgid 副本。 */
C_API int c_mo_catalog_translate_plural (const CMoCatalog* catalog, CStringView msgid, CStringView msgidPlural,
                                         uint64_t n, char** translation);
/** 按 GNU gettext context 查询双形式翻译；未命中时返回对应原文副本。 */
C_API int c_mo_catalog_translate_context_plural (const CMoCatalog* catalog, CStringView context, CStringView msgid,
                                                 CStringView msgidPlural, uint64_t n, char** translation);
C_API int c_gettext (const CMoCatalog* catalog, CStringView msgid, char** translation);
C_API int c_dgettext (const CMoCatalog* catalog, CStringView domain, CStringView msgid, char** translation);
C_API int c_ngettext (const CMoCatalog* catalog, CStringView msgid, CStringView msgidPlural, uint64_t n,
                      char** translation);
C_API int c_dngettext (const CMoCatalog* catalog, CStringView domain, CStringView msgid, CStringView msgidPlural,
                       uint64_t n, char** translation);

C_END_EXTERN_C

#endif
