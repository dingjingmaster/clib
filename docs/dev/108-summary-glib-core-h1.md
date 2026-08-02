# GLib core H.1 Wakeup 原语首切片总结

> 文档元数据
> - 文件编号：108
> - 文档类型：summary
> - 文件路径：docs/dev/108-summary-glib-core-h1.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `CWakeup`，提供初始化、signal、consume、句柄查询和清理。
- POSIX 使用非阻塞 pipe，Windows 使用手动复位 Event。
- 重复 signal 可合并；consume 清空当前唤醒状态。
- 接入静态库、共享库、聚合头、独立头、安装消费者和导出白名单。

## 2. 公共契约

- Wakeup 拥有内部平台句柄，调用方不得关闭 `c_wakeup_handle()` 返回的句柄。
- signal/consume 不允许并发调用同一个对象；Context/Loop 集成前不承诺线程安全。
- handle 仅用于平台等待 API，不承诺其数值跨平台等价。
- 当前不修改既有 Context、MainLoop、Source 的调度和生命周期 ABI。

## 3. 验证结果

- Wakeup 静态/共享与独立头定向测试：3/3。
- 覆盖空消费、重复 signal、consume、句柄查询和清理。
- Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

Poll descriptor、Context 集成、custom Source、attach/detach 和 thread-default context 仍需独立契约。
