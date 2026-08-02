# M14 进程启动调研

进程首切片收敛为启动、等待和退出码三个契约，不暴露 POSIX `pid` 或 Windows `HANDLE`。调用方提供以 NULL 终止的 argv，等待完成后才允许释放进程对象。

POSIX 使用 `fork/execvp/waitpid`，Windows 使用 `CreateProcessA/WaitForSingleObject/GetExitCodeProcess`。本切片不处理管道、环境定制、工作目录、终止、信号或事件循环子进程源。
