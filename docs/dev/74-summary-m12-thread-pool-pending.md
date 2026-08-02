# M12 线程池待处理数量阶段总结

已完成 `c_thread_pool_pending()` 首切片：返回线程安全队列中当前尚未被 worker 取出的任务数量快照，不包含正在执行的任务；结果可随并发 push/cancel 变化，取消后可观察到队列归零。

验证结果：全量 CTest 263/263；线程池、导出和头文件消费者 TSan 3/3、ASan/UBSan 3/3 通过；静态/共享构建、格式检查和动态依赖检查通过。

## 安全门禁

- 风险矩阵：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 破坏性操作：无；未执行回退、清理、历史改写或推送。
- 用户已有修改：无；工作区改动均属于本切片。
- 残余风险：Windows 平台 CI 尚未覆盖；数量仅为瞬时快照，不提供与 push/cancel 的原子性。
