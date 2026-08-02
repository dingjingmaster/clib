# M14 进程超时等待调研

超时等待首切片在不改变进程所有权的前提下提供有限等待：完成时写入退出码并标记 waited，超时返回 `ETIMEDOUT`，对象仍可继续 terminate/wait/free。

POSIX 使用 `waitpid(WNOHANG)` 配合短暂 nanosleep，Windows 使用 `WaitForSingleObject` 超时参数。本切片不提供异步回调、取消等待或事件循环集成。
