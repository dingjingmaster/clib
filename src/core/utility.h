#ifndef CLIB_UTILITY_H
#define CLIB_UTILITY_H

#include <clib/macro.h>
#include <clib/types.h>

C_BEGIN_EXTERN_C

/**
 * @brief 注册进程正常退出时调用的无参数回调。
 * @param function: 退出回调；不得为 NULL。
 * @return 成功返回 0；参数无效或注册失败返回 -1 并设置 errno。
 * @note 回调不接收参数、不归 clib 管理，也不能取消；多个回调按注册逆序执行。
 */
C_API int c_atexit (CVoidFunc function);

C_END_EXTERN_C

#endif
