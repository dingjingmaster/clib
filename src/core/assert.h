#ifndef CLIB_ASSERT_H
#define CLIB_ASSERT_H

#include <clib/macro.h>

#include <stdbool.h>

C_BEGIN_EXTERN_C

typedef void (*CAssertFunc) (const char* expression, const char* file, int line, void* userData);

/** @brief 检查断言条件；失败时同步调用回调但不终止进程。 */
C_API bool c_assert_check (bool condition, const char* expression, const char* file, int line, CAssertFunc callback,
                           void* userData);

C_END_EXTERN_C

#endif
