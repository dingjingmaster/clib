# GLib core H.5 Source Poll 事件首切片总结

> 文档元数据
> - 文件编号：112
> - 文档类型：summary
> - 文件路径：docs/dev/112-summary-glib-core-h5.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- 新增 `c_source_new_poll()`，将 Source 等待路径接入 `c_poll_wait()`。
- 支持调用方选择 `C_POLL_IN`、`C_POLL_OUT`、`C_POLL_ERR` 和 `C_POLL_HUP`。
- Poll Source 只投递一次；回调返回 true 不会自动重复轮询。
- Source 不关闭、不释放调用方传入的句柄。

## 2. 公共契约

- `context` 和 `func` 必须非 NULL，`handle` 必须为非负值，事件掩码必须非零且只包含已支持位。
- POSIX 使用文件描述符；Windows 复用 `c_poll_wait()` 的 socket 句柄子集，不承诺任意 Windows HANDLE。
- Source destroy 会等待平台等待线程结束；调用方必须保证句柄在 Source destroy 返回前有效。
- Poll Source 不支持 attach/detach、ready time、prepare/query/check 或跨 Context 迁移。

## 3. 验证结果

- Source 静态/共享、导出、C99/C++ 头文件和安装消费者定向回归通过。
- POSIX 管道可读事件规范测试通过，覆盖句柄非拥有和单次回调语义。
- Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

更完整的事件循环集成、可取消的句柄等待、attach/detach 和 ready time 仍需单独冻结契约；当前不扩展这些 ABI。
