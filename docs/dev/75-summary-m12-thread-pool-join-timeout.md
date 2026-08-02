# M12 线程池超时 join 阶段总结

已完成 `c_thread_pool_join_timeout()` 首切片：使用单调总超时预算等待 worker，超时不终止线程；线程池记录逐 worker join 状态，解除阻塞后可再次调用继续回收，全部 worker 完成后才允许 free。

验证结果：全量 CTest 263/263；线程池、导出和头文件消费者 TSan 3/3、ASan/UBSan 3/3 通过；静态/共享构建、格式检查和动态依赖检查通过。

## 安全门禁

- 风险矩阵：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 破坏性操作：无；未执行回退、清理、历史改写或推送。
- 用户已有修改：无；工作区改动均属于本切片。
- 残余风险：Windows 平台 CI 尚未覆盖；超时不提供强制终止，调用方仍需负责解除 worker 阻塞。
