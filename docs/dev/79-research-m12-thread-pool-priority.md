# M12 ThreadPool 任务优先级调研

## 路由结论

- 需求级别：L3。
- 风险标签：`concurrency, lifecycle, memory, public-contract, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 推荐契约

- 新增 `c_thread_pool_push_priority(CThreadPool*, int, void*)`；旧 `push()` 等价
  于优先级 0。
- 数值越小越先执行，同优先级保持 FIFO。
- 优先级只影响尚未被 worker 取出的任务；执行中的任务不打断。
- cancel、pending、close/join/free 返回值和任务所有权保持现有语义。
- 线程池内部使用私有拥有型优先队列，不改变 `CAsyncQueue` 公共 ABI，不引入
  第三方或系统运行时依赖。

## 风险

- 入队排序、worker 等待/唤醒和取消回调必须在同一锁协议下完成。
- 队列节点分配失败时不得接管任务；关闭后不得泄漏包装节点。
- 线程池释放前仍须完成 worker join；执行中任务仍由原回调处理。

## 结论

该 API 与现有 Context 优先级契约一致，且可通过私有队列实现，作为 M12 高级
线程控制的最小切片推进。
