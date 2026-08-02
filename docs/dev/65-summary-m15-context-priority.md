# M15 Context 优先级任务阶段总结

已完成 Context 优先级任务投递首切片：新增 `c_context_invoke_priority()`，数值越小越先执行，同优先级保持 FIFO；原有 `c_context_invoke()` 继续使用默认优先级 0。Context 内部改为 mutex/condition 保护的有序任务链表，任务回调在锁外执行；关闭时唤醒等待者并丢弃未执行任务。

验证结果：全量 CTest 263/263；Context、MainLoop、Source、导出和安装消费者 TSan 5/5、ASan/UBSan 5/5 通过；格式检查、静态/共享构建和安装消费通过。

## 安全门禁

- 风险矩阵：L3。
- 风险标签：`public-contract, concurrency, lifecycle, release`。
- 验证范围：模块或关键链路。
- 破坏性操作：无；未执行回退、清理、历史改写或推送。
- 用户已有修改：无；工作区改动均属于本切片。
- 残余风险：动态优先级调整、任务取消、截止时间和饥饿防护未实现；非 Linux 平台仍待平台 CI 覆盖。
