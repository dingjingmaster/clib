# M12 ThreadPool 全部错误集合调研

## 路由结论

- 需求级别：L3
- 风险标签：`public-contract, abi, concurrency, memory, ownership, performance-critical`
- 当前阶段：Research；新增 opt-in ABI，不改变既有线程池默认资源行为
- 验证范围：错误集合生命周期、并发记录、OOM 降级、ABI 和发布接线

## 现状与缺口

ThreadPool 当前仅保留首个任务失败；运行中快照已在 204 切片完成。多 worker
场景下其余失败详情会丢失，M12 矩阵仍将“全部错误集合”列为未完成能力。

## 冻结方案

- 新增 `c_thread_pool_new_with_result_collect()`，只有该 opt-in result pool
  收集全部任务失败；现有 `new_with_result()` 继续只保留首个失败，避免隐式
  增加每个任务的内存开销。
- 新增 `c_thread_pool_get_failures()`，要求 pool 已成功 join，并返回调用方拥有
  的 `CError**` 数组和数量。数组由 `c_malloc()` 分配，每个元素由调用方使用
  `c_error_free()` 释放；无失败时返回 `errors == NULL, count == 0`。
- 返回集合按 worker 记录失败的线性化顺序排列，不承诺入队、优先级或完成顺序；
  取消、投递失败和普通 `CThreadPoolFunc` 不进入集合。
- 查询只读且可重复调用，不清除池内集合；pool 释放时统一释放内部记录。
- 集合查询只允许 collect pool。普通 result pool 返回 `ENOTSUP`；未 join 返回
  `EBUSY`；参数位置非空约束和输出强失败保持不变。

## OOM 与线程边界

worker 记录失败时，内部记录节点分配失败不会中止任务或破坏首个失败状态，线程
池标记集合不完整。之后 `c_thread_pool_get_failures()` 返回 `ENOMEM`，不返回
不完整集合。查询复制错误或分配输出数组失败同样返回 `ENOMEM`，不修改输出参数。
记录和状态均由既有 pool mutex 保护；不增加新的锁或公共原子类型。pool 仍须由
调用方先 join，再 free；不支持收集中的并发查询快照。

## 排除项

不实现错误清除、错误集合迭代器、最大集合容量、动态 worker、多调用者 join 或
把多个错误拼接成 `CError` cause 链。容量上限和流式消费需要独立 API 设计。
