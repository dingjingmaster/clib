# M15 MainLoop 有界运行调研

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 目标与边界

为 `CMainLoop` 增加总时限运行能力，使调用方可以等待事件一段时间后返回控制权。正常收到 `quit` 返回 0；达到总预算返回 -1 并设置 `ETIMEDOUT`；超时不销毁 Loop，后续仍可继续运行或 quit/free。

## 方案

- 复用 `c_context_iteration_timeout()`，以 `c_time_monotonic_us()` 计算单调绝对截止时间。
- 每次处理任务使用剩余预算，连续任务不能重置整个超时。
- `timeoutMs == 0` 执行一次非阻塞检查；若没有 quit 或任务则超时。
- 不改变现有 `c_main_loop_run()`、quit 唤醒和 free 前必须停止的语义。

## 关键风险

- 单调时间计算和毫秒向上取整不能造成明显超时超预算。
- quit 与任务执行的先后必须保持现有 Context 锁外回调和唤醒行为。
- 超时路径不得释放 Loop 或 Context；Windows 平台留待 CI 编译/运行覆盖。
