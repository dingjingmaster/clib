#ifndef CLIB_IDNA_H
#define CLIB_IDNA_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 将 UTF-8 域名按严格 IDNA2008 规则转换为 ASCII A-label 域名。
 * @param domain: UTF-8 域名视图。
 * @param buffer: 接收 ASCII 结果的位置；容量查询时可以为 NULL。
 * @param capacity: buffer 容量。
 * @param required: 接收所需字节数的位置，不可为 NULL。
 * @param errorOffset: 接收首个错误 UTF-8 字节偏移的位置，不可为 NULL。
 * @return 成功返回 0；输入、IDNA 规则、容量或内存错误返回 -1 并设置 errno。
 * @note 不执行 DNS，不使用 locale/ICU/libidn；允许单个末尾根点。
 */
C_API int c_idna_to_ascii (CStringView domain, char* buffer, size_t capacity, size_t* required, size_t* errorOffset);

/**
 * @brief 将 ASCII A-label 域名按严格 IDNA2008 规则转换为 UTF-8 U-label 域名。
 * @param domain: ASCII 域名视图。
 * @param buffer: 接收 UTF-8 结果的位置；容量查询时可以为 NULL。
 * @param capacity: buffer 容量。
 * @param required: 接收所需字节数的位置，不可为 NULL。
 * @param errorOffset: 接收首个错误字节偏移的位置，不可为 NULL。
 * @return 成功返回 0；输入、A-label、IDNA 规则、容量或内存错误返回 -1 并设置 errno。
 */
C_API int c_idna_to_unicode (CStringView domain, char* buffer, size_t capacity, size_t* required, size_t* errorOffset);

/**
 * @brief 按 Unicode 17.0.0 的非过渡 UTS #46 映射后执行严格 IDNA2008 ToASCII。
 * @note 这是显式兼容接口，不改变 c_idna_to_ascii() 的严格输入语义；不使用 ICU/libidn。
 */
C_API int c_idna_uts46_to_ascii (CStringView domain, char* buffer, size_t capacity, size_t* required,
                                 size_t* errorOffset);

/**
 * @brief 按非过渡 UTS #46 映射后执行严格 IDNA2008 ToUnicode。
 * @note 任一映射或严格 IDNA 错误均返回失败；不提供“带警告成功”的状态语义。
 */
C_API int c_idna_uts46_to_unicode (CStringView domain, char* buffer, size_t capacity, size_t* required,
                                   size_t* errorOffset);

C_END_EXTERN_C

#endif
