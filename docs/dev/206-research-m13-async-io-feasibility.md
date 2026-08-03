# M13 非阻塞/异步 I/O 可行性调研

## 结论

当前不实现 M13 非阻塞/异步 I/O，也不新增 E.4 式临时 API。现有
`CChannel` 基于标准 C `FILE*`，面向普通文件的同步 read/write；普通文件的
非阻塞语义本身没有可移植收益。现有 `CPollFd` 只接受调用方提供的
`intptr_t` 句柄，Windows 仅承诺 socket 子集，不能作为 `CChannel` 的通用后端。

真正的异步 I/O 还需要冻结句柄所有权、readiness 与 completion 模型、回调线程、
取消/关闭竞态、Context 生命周期和 POSIX/Windows 后端，范围超过当前 M13 首切片。
文件变化通知同样需要独立 watcher 对象和平台资源回收语义。

## 保留边界

- 保持 `CChannel` 同步单次 read/write/close 和非并发共享契约。
- 保持 `CPollFd` 为调用方借用句柄的 readiness 等待原语，不把它隐式绑定到
  `CChannel` 或事件循环。
- 下一次若进入 M13，先单独设计可移植 `CIOHandle`/watcher 生命周期，再决定
  readiness 或 completion API；本次不修改 ABI。
