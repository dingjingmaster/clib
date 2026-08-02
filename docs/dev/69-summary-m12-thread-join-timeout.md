# M12 线程超时等待阶段总结

已完成 `c_thread_join_timeout()` 首切片：线程完成时通过平台 mutex/condition 发布完成状态，调用方可在指定毫秒内等待并回收线程句柄。超时返回 `ETIMEDOUT`，不取消线程、不释放对象，后续仍可调用 `c_thread_join()` 和 `c_thread_free()`；`timeoutMs == 0` 提供非阻塞检查。

验证结果：全量 CTest 263/263；线程、线程池和线程头文件消费者 TSan 5/5、ASan/UBSan 5/5 通过；静态/共享构建、导出、安装消费者、格式检查和动态依赖检查通过。

## 安全门禁

- 风险矩阵：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 破坏性操作：无；未执行回退、清理、历史改写或推送。
- 用户已有修改：无；工作区改动均属于本切片。
- 残余风险：Windows 平台 CI 尚未覆盖；不提供取消、强制终止或多调用方并发 join 语义。
