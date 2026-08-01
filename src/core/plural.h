#ifndef CLIB_PLURAL_H
#define CLIB_PLURAL_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

/**
 * @brief 按显式 locale 名称计算 GNU gettext 风格的复数形式索引。
 * @note 不读取进程 locale；未知语言使用 n==1 为单数、其他为复数的二形式规则。
 */
C_API int c_plural_index (CStringView locale, uint64_t n, size_t* index);

C_END_EXTERN_C

#endif
