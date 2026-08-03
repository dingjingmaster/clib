# M12 ThreadPool 运行中失败快照调研

## 路由结论

- 需求级别：L3
- 风险标签：`public-contract, abi, concurrency, memory, ownership, performance-critical`
- 当前阶段：Research；先新增最小查询 API，不改变既有任务回调和 join 语义
- 验证范围：线程池源码、错误所有权、ABI、并发回归和发布接线

## 现状与缺口

`CThreadPool` 已支持 opt-in `CThreadPoolResultFunc` 和 join 后的首个失败查询，
但 `c_thread_pool_get_failure()` 在 worker 尚未全部 join 时返回 `EBUSY`。调用方
无法在长时间运行的线程池中观察“已有失败、仍有任务执行”的状态。M12 能力矩阵
把“运行中错误快照”列为确实需要新 API 的能力。

## 冻结的最小语义

- 新增 `c_thread_pool_get_failure_snapshot()`，仅适用于 result pool；旧的
  `c_thread_pool_new()`、回调类型和 `c_thread_pool_get_failure()` 语义不变。
- 返回 `0` 表示截至查询线性化点尚未观察到失败，返回 `1` 表示存在失败并通过
  `CError**` 返回首个失败的独立副本，返回 `-1` 表示参数无效或副本分配失败。
- 查询不要求 pool 已 close 或 join；快照只反映已经由 worker 记录的失败，不能
  推断尚未执行、正在执行或未来任务的结果。
- 查询不清除状态，可重复调用；每次成功返回的错误副本由调用方使用
  `c_error_free()` 释放。
- “首个”按 worker 观察时序确定，不承诺入队顺序或优先级顺序。取消、投递失败
  和普通 `CThreadPoolFunc` 不产生任务失败。

## 排除项与风险

本切片不实现全部错误集合、错误迭代器、错误清除、运行中取消、动态 worker 或
多调用者 join；这些能力需要独立的错误集合所有权和内存上限 Research。失败状态
和首个错误已经由线程池 mutex 保护；快照在同一锁下复制错误，释放锁后才写入
调用方输出。副本分配失败不改变线程池状态。
