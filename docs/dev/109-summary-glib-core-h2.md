# GLib core H.2 Poll 轮询首切片总结

> 文档元数据
> - 文件编号：109
> - 文档类型：summary
> - 文件路径：docs/dev/109-summary-glib-core-h2.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `CPollFd` 和 `c_poll_wait()`。
- POSIX 使用 `poll()`，Windows 使用 `WSAPoll()` socket 句柄子集。
- 支持读、写、错误、挂起事件和毫秒超时；接入 Wakeup 的 Linux 可读事件测试。
- 接入静态库、共享库、聚合头、独立头、安装消费者和导出白名单。

## 2. 公共契约

- `CPollFd.handle` 为平台句柄整数，调用方负责句柄生命周期。
- `c_poll_wait()` 返回就绪项数量；超时返回 0，失败返回 -1 并设置 errno。
- `revents` 由函数覆盖；同一数组不允许并发修改或等待。
- Windows 当前只承诺 `WSAPoll` 支持的 socket 句柄，不把 Wakeup Event 直接作为 Poll 输入。

## 3. 验证结果

- Poll 静态/共享、独立头、导出和安装消费者：5/5。
- 覆盖空轮询、非法参数、Wakeup 可读事件和 consume。
- Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

Context/Source 集成、跨平台非 socket 句柄等待、custom Source 和 thread-default context 仍需独立契约。
