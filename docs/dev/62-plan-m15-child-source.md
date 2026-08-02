# M15 Child Source 计划

- 增加 `c_source_new_child()` 和带退出码的 Child 回调类型。
- 使用有限 `c_process_wait_timeout()` 轮询，避免 destroy 被无限阻塞。
- 固化进程非拥有、退出码传递、取消、join 和排队任务引用语义。
- 接入导出、头文件、POSIX/Windows 进程行为和双产物测试。
- 运行全量 CTest、TSan、ASan/UBSan、格式和安装消费者验证。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出和安装消费者验证均通过。
