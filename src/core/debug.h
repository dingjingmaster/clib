#ifndef CLIB_DEBUG_H
#define CLIB_DEBUG_H

#include <clib/macro.h>

#include <stddef.h>
#include <stdint.h>

C_BEGIN_EXTERN_C

typedef struct
{
    const char* key;
    uint32_t    value;
} CDebugKey;

/** @brief 解析调试选项并返回组合位；未知项忽略，help 输出可用项。 */
C_API uint32_t c_parse_debug_string (const char* string, const CDebugKey* keys, size_t count);

C_END_EXTERN_C

#endif
