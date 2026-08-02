# M12 线程池待处理数量调研

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 目标与边界

为 `CThreadPool` 暴露当前队列中尚未被 worker 取出的任务数量，支持调用方观察 drain/取消进度。该数量是瞬时快照，不包含正在执行的任务，不承诺与后续 push/cancel 原子绑定。

## 方案

- 新增 `c_thread_pool_pending()`，直接复用线程安全 `c_async_queue_length()`。
- NULL 参数返回 0 并设置 `EINVAL`。
- 不改变 worker 调度、任务所有权、close/join/free 或取消回调语义。

## 关键风险

- 并发 worker/push/cancel 下数量可能在返回后立即变化，文档必须明确快照语义。
- 读取不能暴露内部队列或锁，也不能要求调用方同步线程池生命周期。
- Windows 行为复用现有平台队列实现，Linux sanitizer 覆盖。
