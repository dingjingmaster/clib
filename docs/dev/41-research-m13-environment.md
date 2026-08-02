# M13 环境变量调研

环境变量 API 需要避免返回平台维护的借用指针，因此首切片让 `get` 返回使用 `c_free()` 释放的独立副本；`set` 和 `unset` 使用 `0/-1 + errno`。变量名要求非空且不包含 `=`，变量值允许为空字符串。

POSIX 使用 `getenv/setenv/unsetenv`，Windows 使用 `GetEnvironmentVariableA/SetEnvironmentVariableA`。本切片不提供环境快照、线程级环境或隐式环境继承控制。
