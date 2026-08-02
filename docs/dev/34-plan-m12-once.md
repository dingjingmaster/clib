# M12 COnce 计划

- 增加 `COnce`、`COnceFunc`、`C_ONCE_INIT` 和 `init/call` 公共 API。
- 使用 0/1/2 原子状态机，保证并发调用时回调只执行一次，并建立完成后的顺序一致可见性。
- 接入聚合头、构建、安装、导出和独立头测试；竞争测试使用已有 Threads 测试设施。
- 验证静态/共享、全量 CTest、TSan、ASan/UBSan、格式和依赖；不扩展线程、TLS 或队列 API。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出/安装消费者和动态依赖检查均通过。
