# M12 ThreadPool 任务失败传播最小 API 草案

## 设计目标

在不改变现有 `CThreadPoolFunc`、构造函数、push、join 和 `join_timeout` ABI 的前提下，为明确选择失败传播的调用方提供：

- 任务成功/失败返回值；
- 可选的 `CError` 详细错误；
- 线程池完成后的首个失败查询；
- 与 pending 取消、投递失败和 worker 回收失败清晰区分的结果语义。

## 候选公共类型

```c
typedef int (*CThreadPoolResultFunc)(void* task, void* userData, CError** error);
```

回调约定：

- 返回 `0` 表示任务成功；
- 返回 `-1` 表示任务失败；
- `error` 可以为 NULL；回调失败时可以创建并写入一个由线程池接管的 `CError`；
- 回调成功时不得留下错误对象；
- 回调不转移 `task` 所有权，任务所有权仍由线程池既有执行/取消规则管理；
- 回调运行在线程池 worker 线程，不能依赖调用线程的 `errno` 作为结果通道。

## 候选 API

```c
C_API CThreadPool* c_thread_pool_new_with_result(
    size_t threadCount,
    CThreadPoolResultFunc func,
    void* userData
);

C_API int c_thread_pool_get_failure(
    const CThreadPool* pool,
    CError** error
);
```

建议 `c_thread_pool_get_failure()` 返回：

- `0`：没有任务失败，`*error` 保持 NULL；
- `1`：存在任务失败，返回首个失败的独立深拷贝；
- `-1`：参数无效、尚未完成 join 或复制失败，并设置 `errno`；失败时不修改 `*error`。

`error` 非 NULL 且调用前必须为 NULL。查询不清除线程池内部错误，可以在成功 join 后重复查询；每次返回独立副本。这样线程池继续拥有内部错误，调用方只负责释放返回副本。

## 生命周期和并发

- `get_failure()` 只有在 `join()` 或 `join_timeout()` 成功后允许调用；超时后查询返回 `-1`/`EBUSY`，避免读取仍在并发写入的结果。
- `join()`/`join_timeout()` 的返回值仍只表示 worker 是否完成回收，不因任务失败改变含义。
- 任务失败在 worker 观察到回调返回 `-1` 的线性化点记录；首个失败按实际完成时序确定，不按优先级或入队顺序保证。
- 后续失败不覆盖首个失败；若首个错误对象分配失败，仍保留失败状态，并以通用错误替代详细错误。
- `cancel_pending()` 不调用结果回调，不记录任务失败；push 失败同样不记录任务失败。
- `free()` 前仍必须成功 join，且不得与回调、join、取消或错误查询并发。

## 兼容性与取舍

保留旧 `c_thread_pool_new()`，旧池继续使用 `CThreadPoolFunc`，其任务结果保持“不可观察”。新构造函数创建的池统一使用结果回调，避免在每个任务节点中增加回调指针、用户数据和混合模式状态。

不推荐修改现有 `CThreadPoolFunc` 或让现有 join 返回任务错误：前者破坏函数指针 ABI，后者混淆 worker 生命周期与业务结果。也不推荐把所有失败串成 `CError` cause 链；并发任务失败不是单一因果链，全部错误集合应另立类型和 API。

## 尚待确认

1. `CThreadPoolResultFunc` 是否需要允许返回任意非零值，还是固定只接受 `0/-1`。
2. 通用失败的错误域和稳定错误码如何命名。
3. 新构造函数是否需要与优先级、取消和线程池关闭的所有现有 API 自动兼容。
4. `get_failure()` 在 join 成功后才可调用的限制是否满足所有调用场景；若需要运行中观测，必须另定义快照和并发所有权。

本草案不是已发布 API；下一步应先评审上述四项，再进入实现 Plan。
