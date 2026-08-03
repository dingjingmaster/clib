# M13 IOHandle 与 watcher 总结

已确认异步 I/O 需要独立 watcher 生命周期和跨平台句柄模型；当前保持
`CChannel`、`CPollFd` 与既有 I/O Source 契约不变，后续再单独实现借用式
readiness watcher。
