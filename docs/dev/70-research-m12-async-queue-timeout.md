# M12 异步队列超时弹出调研

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 目标与边界

为 `CAsyncQueue` 增加带毫秒上限的阻塞弹出，避免生产者缺失或关闭异常时调用方永久等待。成功弹出返回 true；在限定时间内没有元素返回 false 并设置 `ETIMEDOUT`；队列关闭且没有剩余元素仍返回 false，但不把关闭误报为超时。

## 方案

- 复用现有 mutex/condition 和平台超时等待适配，不增加线程或轮询。
- 在锁内循环检查队列与关闭状态，处理 condition 虚假唤醒。
- `timeoutMs == 0` 执行非阻塞检查，空队列设置 `ETIMEDOUT`。
- 已入队元素优先于关闭状态被取出；关闭空队列立即返回 false。
- 不改变现有 `c_async_queue_pop()`、push、close 和析构语义。

## 关键风险

- 超时、关闭和入队通知的先后顺序必须在同一把锁下判断。
- 超时失败不得写入输出指针或消费队列元素。
- 超时路径必须允许后续 push/close/free 按现有生命周期运行。
- Windows 行为本轮仅做代码审查，Linux 运行 sanitizer 覆盖。
