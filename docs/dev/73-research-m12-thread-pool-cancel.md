# M12 线程池待处理任务取消调研

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 目标与边界

为线程池提供显式取消待处理任务的能力，避免关闭前只能等待队列全部 drain。取消只作用于尚未被 worker 取出的任务；正在执行的回调不强制终止、不注入取消点。

## 方案

- 新增 `c_thread_pool_cancel_pending()`，要求调用方提供任务取消回调和数量输出。
- 复用线程安全 `CAsyncQueue::try_pop()` 循环取出待处理任务，并逐个调用取消回调。
- 不自动关闭线程池，不改变 worker、push、close、join/free 语义。
- 取消回调负责释放或转移任务所有权；缺少取消回调时拒绝操作，避免静默泄漏或错误释放。

## 关键风险

- worker 与取消者并发竞争时，只保证取消当时仍在队列中的任务，数量不能预先假定。
- 取消回调在队列锁外执行，允许回调安全调用其他 clib API。
- 调用方必须停止继续 push 或自行同步 push/取消边界；接口不提供批次隔离。
- Windows 行为本轮留待平台 CI，Linux 运行 sanitizer 覆盖。
