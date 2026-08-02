# M15 MainLoop 有界运行阶段总结

已完成 `c_main_loop_run_timeout()` 首切片：使用单调时钟计算总截止时间并复用 Context 超时迭代；收到 `quit` 返回 0，超过总预算返回 `ETIMEDOUT`，`timeoutMs == 0` 执行一次非阻塞检查，连续任务不会重置预算。

验证结果：全量 CTest 263/263；MainLoop、导出和头文件消费者 TSan 3/3、ASan/UBSan 3/3 通过；静态/共享构建、格式检查和动态依赖检查通过。

## 安全门禁

- 风险矩阵：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 破坏性操作：无；未执行回退、清理、历史改写或推送。
- 用户已有修改：无；工作区改动均属于本切片。
- 残余风险：Windows 平台 CI 尚未覆盖；有界运行不提供取消当前回调或任务公平性保证。
