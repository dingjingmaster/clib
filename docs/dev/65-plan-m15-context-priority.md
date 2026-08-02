# M15 Context 优先级任务计划

- 增加 `c_context_invoke_priority()` 公共 API，并让 `c_context_invoke()` 复用默认优先级 0。
- 将 Context 内部队列改为 mutex/condition 保护的优先级有序链表，同优先级保持插入顺序。
- 保持阻塞/非阻塞 iteration、pending、close/free 和 MainLoop 唤醒语义。
- 增加优先级顺序、同优先级 FIFO、关闭拒绝和静态/共享构建回归测试。
- 运行格式、全量 CTest、TSan、ASan/UBSan、导出和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
