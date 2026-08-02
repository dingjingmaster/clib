# M12 线程超时等待调研

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 目标与边界

为 `CThread` 增加可区分超时的 join 能力，使调用方能够在等待工作线程时保留控制权；超时不取消线程、不释放线程对象，调用方仍可继续使用原有 `c_thread_join()` 完成回收。

## 现状与方案

当前 `c_thread_join()` 只有无限等待，`CThread` 已拥有平台线程句柄，但没有可观察的完成状态。直接依赖 `pthread_timedjoin_np()` 或 `pthread_tryjoin_np()` 会引入 GNU/POSIX 扩展差异，因此采用现有平台等待适配层：

- 线程入口结束时在内部 mutex 下设置完成标记并广播 condition。
- POSIX 使用 `pthread_cond_timedwait()`；Windows 使用 `SleepConditionVariableCS()`。
- 公共 `c_thread_join_timeout()` 返回 `0` 表示已 join，超时返回 `-1` 并设置 `ETIMEDOUT`；超时不改变 joined 状态。
- `timeoutMs == 0` 执行非阻塞检查；成功完成后仍通过平台 join 回收句柄。

不增加取消、强制终止、detach 或多调用方并发 join 语义；现有 `c_thread_join()` 和 `c_thread_free()` 契约保持不变。

## 关键风险

- condition 必须在平台线程完成后通知，避免超时检查与完成通知之间的竞态。
- 线程对象释放前必须销毁内部等待资源；超时路径不得提前释放对象。
- 超时计算使用平台等待需要的时钟/单位转换，不能把超时误当成线程取消。
- 非 Linux 平台本轮只能做编译审查，Windows 行为留待平台 CI。
