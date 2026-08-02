# M15 Context 超时迭代调研

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 目标与边界

为 `CContext` 增加有界等待迭代，避免事件循环调用方只能选择立即返回或永久阻塞。任务已存在时立即执行；超时返回 false 并设置 `ETIMEDOUT`；已关闭且无任务时立即返回 false，不报告超时。

## 方案

- 复用现有 Context mutex/condition 和平台毫秒超时等待。
- 锁内循环检查任务队列与 closed 状态，任务取出后锁外执行回调。
- `timeoutMs == 0` 等价于非阻塞检查，但可通过 `ETIMEDOUT` 区分“尚无任务”。
- 不改变优先级排序、同优先级 FIFO、回调锁外执行和释放时丢弃任务语义。

## 关键风险

- 超时、关闭和任务投递必须在同一锁下判定，避免丢失唤醒。
- 回调仍必须在解锁后执行，防止回调重入 Context 造成死锁。
- 超时和关闭路径不得释放或修改任务输出；Windows 行为留待平台 CI。
