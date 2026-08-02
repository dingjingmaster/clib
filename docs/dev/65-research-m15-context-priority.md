# M15 Context 优先级任务调研

现有 `CContext` 使用单个 FIFO `CAsyncQueue`，能够安全投递任务但无法让唤醒、控制或停止任务优先于普通工作。事件循环需要一个明确且可验证的优先级边界。

首切片新增 `c_context_invoke_priority()`：优先级使用 `int`，数值越小越先执行；同一优先级保持 FIFO。现有 `c_context_invoke()` 固定使用优先级 0，保持已有调用方行为。Context 内部改为受平台 mutex/condition 保护的有序单链任务队列，回调仍在锁外执行；关闭时丢弃未执行任务并释放用户数据记录。

不包含动态优先级调整、饥饿防护、截止时间、任务取消和跨 Context 调度。
