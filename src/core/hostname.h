#ifndef CLIB_HOSTNAME_H
#define CLIB_HOSTNAME_H

#include <clib/macro.h>
#include <clib/string-view.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 校验 ASCII hostname 的标签和长度规则。
 * @param hostname: 待校验的 ASCII hostname 视图。
 * @param allowTrailingDot: 是否允许表示绝对名称的单个末尾根点。
 * @param errorOffset: 接收首个非法字节偏移的位置，不可为 NULL；成功时写入 hostname.size。
 * @return 成功返回 0；参数无效或 hostname 违反 ASCII LDH/长度规则时返回 -1 并设置 errno。
 * @note 不执行 DNS 查询，不处理 IDN；每个标签最多 63 字节，名称主体最多 253 字节。
 */
C_API int c_hostname_validate (CStringView hostname, bool allowTrailingDot, size_t* errorOffset);

C_END_EXTERN_C

#endif
