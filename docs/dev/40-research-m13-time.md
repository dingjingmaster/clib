# M13 时间基础调研

M13 首切片先收敛为两个平台时钟 API：单调微秒时钟用于超时和耗时计算，Unix 实时微秒时钟用于时间戳。两者都通过输出参数返回，失败使用 `-1 + errno`，不暴露平台句柄或 `struct timespec`。

POSIX 使用 `clock_gettime(CLOCK_MONOTONIC/CLOCK_REALTIME)`；Windows 使用 `QueryPerformanceCounter` 和 `GetSystemTimeAsFileTime`。本切片不包含时区数据库、日期格式化、环境变量、文件或 Channel，也不引入第三方源码。
