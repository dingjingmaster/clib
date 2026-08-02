# M14 进程 stderr 管道调研

在现有 stdin/stdout 管道基础上补充独立 stderr 管道，使调用方能够分别读取子进程的标准输出和错误输出，避免错误输出混入 stdout。普通 spawn 和未请求管道的进程不改变行为。

POSIX 将第三个匿名管道通过 `dup2()` 接到子进程 `STDERR_FILENO`；Windows 为 `CreateProcessA()` 配置独立继承的标准错误句柄。父端 stderr 句柄由 `CProcess` 管理，并支持显式关闭和 `c_process_free()` 兜底释放。本切片不提供 stderr 重定向到文件或异步多路复用。
