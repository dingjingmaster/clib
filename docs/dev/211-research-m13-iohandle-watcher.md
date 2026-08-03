# M13 IOHandle 与 watcher 调研

## 结论

当前不实现 `CIOHandle`/watcher 公共 API。现有 `CChannel` 是同步 `FILE*` 文件流，
`CPollFd` 是调用方借用句柄的一次性 readiness 等待，`CSource` 复用 poll 并且不
拥有句柄；三者不能无歧义地合并成异步对象。

## 需要先冻结的契约

- 句柄类型和平台支持：POSIX fd、Windows socket、Windows HANDLE 是否分层支持。
- readiness 与 completion 的模型：事件是否边沿/水平触发，回调是否在 Context 线程执行。
- watcher 是否拥有句柄；close/destroy 与已入队或正在执行回调的竞态。
- 同一句柄的多 watcher、重复注册、取消后的回调保证和 Context 生命周期。
- 普通文件、管道、socket 和进程管道是否属于同一 API，超时和错误如何映射。

## 建议

后续先设计独立的借用式 readiness watcher，限定平台句柄子集，并明确 destroy 后
不再新增回调；不要修改 `CChannel`、`CPollFd` 或既有 I/O Source ABI。本次不改代码。
