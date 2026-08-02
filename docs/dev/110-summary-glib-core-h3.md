# GLib core H.3 Context Wakeup 集成首切片总结

> 文档元数据
> - 文件编号：110
> - 文档类型：summary
> - 文件路径：docs/dev/110-summary-glib-core-h3.md
> - 最后更新：2026-08-02
> - 关联计划：docs/dev/91-plan-glib-core-gap.md

## 1. 完成内容

- Context 内部持有 `CWakeup`，任务投递同步触发 wakeup。
- 新增 `c_context_handle()` 和 `c_context_wakeup()`。
- MainLoop 保留兼容任务唤醒路径，同时复用 Context 的条件通知和 Wakeup 状态。
- 不改变已有任务优先级、FIFO、释放和 Source ABI。

## 2. 公共契约

- Context handle 由 Context 持有，调用方不得关闭；仅用于平台等待和外部调度集成。
- `c_context_wakeup()` 只保证唤醒等待者，不产生任务；调用方应使用非阻塞 iteration 检查队列。
- Context/handle 可观察，但同一 Context 的释放仍要求外部停止所有使用者；并发 iteration 规则保持原契约。

## 3. 验证结果

- Context/MainLoop 静态/共享、导出和安装消费者：6/6。
- 覆盖句柄查询、显式 wakeup、跨线程 quit 和超时运行。
- Windows、macOS、Android 和远端 CI 继续不在本次验证范围内。

## 4. 后续工作

custom Source、prepare/query/check/dispatch、attach/detach 和 thread-default context 仍需独立契约。
