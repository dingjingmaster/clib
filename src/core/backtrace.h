#ifndef CLIB_BACKTRACE_H
#define CLIB_BACKTRACE_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

/**
 * @brief 捕获当前线程的原始栈帧地址。
 * @param frames: 接收地址的调用方数组；capacity 为 0 时可以为 NULL。
 * @param capacity: 数组容量。
 * @param count: 接收实际地址数量的位置，不可为 NULL。
 * @return 成功返回 0；参数无效或平台采集失败返回 -1 并设置 errno。
 * @note 结果不包含符号名，不分配堆内存，不改变进程控制流；地址只适合当前进程诊断。
 */
C_API int c_backtrace_capture (void** frames, size_t capacity, size_t* count);

C_END_EXTERN_C

#endif
