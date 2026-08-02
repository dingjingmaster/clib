# M12 CThreadId 计划

- 增加 `CThreadId`、`C_THREAD_ID_INVALID`、`c_thread_self()` 和 `c_thread_equal()` 公共 API。
- 使用编译器 TLS 地址生成进程内线程身份；不引入 pthread 或其他系统运行时库。
- 接入聚合头、构建、安装、导出和独立头测试；测试主线程/工作线程身份隔离。
- 验证静态/共享、全量 CTest、TSan、ASan/UBSan、格式、导出、安装消费者和动态依赖。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出/安装消费者和动态依赖检查均通过。
