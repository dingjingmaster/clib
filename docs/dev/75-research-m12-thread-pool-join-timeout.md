# M12 线程池超时 join 调研

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 目标与边界

为 `CThreadPool` 增加带总超时预算的 join，避免关闭线程池时永久等待。超时不终止 worker、不释放线程池；调用方解除阻塞后可再次调用完成 join/free。

## 方案

- 新增 `c_thread_pool_join_timeout()`，使用单调时钟计算总截止时间。
- 线程池记录每个 worker 是否已成功 join，允许部分完成后续接续。
- join 前仍执行 close，保留已入队任务 drain 语义；不自动取消任务。
- 既有 `c_thread_pool_join()` 复用逐线程状态，保持无限等待行为。

## 关键风险

- 超时后不能把已 join 线程再次 join，也不能提前标记整个池已完成。
- 剩余预算按所有 worker 共享，连续线程不能各自重新获得完整 timeout。
- free 只能在全部 worker join 后执行；Windows 行为留待 CI。
