# M14 进程管道调研

管道首切片为 `CProcess` 增加可选的 stdin/stdout 同步管道：父进程通过库 API 向子进程 stdin 写入，或从子进程 stdout 读取；未使用管道的普通 spawn 行为和生命周期保持不变。读写接口采用单次阻塞传输，通过 `transferred` 返回实际字节数；关闭 stdin 用于向子进程传递 EOF。

POSIX 使用匿名 `pipe()`、`fork()` 和子进程 `dup2()`；Windows 使用继承属性的 `CreatePipe()`、`SetHandleInformation()` 和 `CreateProcessA()` 标准句柄。父端点由 `CProcess` 拥有，在 `c_process_free()` 时兜底关闭。本切片不提供 stderr 管道、非阻塞模式、异步事件通知或管道对象跨进程转移。
