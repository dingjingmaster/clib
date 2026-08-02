# M14 进程管道读取超时调研

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 目标与边界

为带管道进程增加 stdout/stderr 有界读取，避免子进程暂不输出时调用方永久阻塞。超时返回 `ETIMEDOUT`；EOF 返回成功且 transferred 为 0；读取仍不拥有或关闭进程管道。

## 方案

- POSIX 使用 `poll()` 等待对应 fd 可读或挂起，再执行单次 read。
- Windows 使用 `PeekNamedPipe()` 检查可读字节并结合平台等待；断管视为 EOF。
- `timeoutMs == 0` 执行非阻塞检查。
- stdout/stderr 分别提供 API，不改变既有阻塞读取、关闭、wait/terminate/free 语义。

## 关键风险

- 管道 EOF、错误和超时必须区分，不能把正常 EOF 报成失败。
- 超时路径不得消费数据或修改 transferred。
- 进程生命周期仍由调用方 wait/terminate/free 管理；Windows 行为留待 CI。
