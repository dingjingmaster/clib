# M15 Timer Source 计划

- 增加 `c_source_new_timeout()` 一次性 Timer API。
- 使用现有 `CThread` 等待毫秒间隔并向 Context 投递回调。
- 固化到期前 destroy、Timer 线程 join 和排队任务引用释放语义。
- 覆盖到期执行、取消、导出、安装和双产物测试。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
