# M12 CTls 计划

- 增加 `CTlsKey`、`c_tls_key_new/free/get/set` 公共 API。
- 复用内部原子适配管理 32 个键槽，使用编译器 TLS 存储每线程值；不引入 pthread 或其他系统运行时库。
- 接入聚合头、构建、安装、导出和独立头测试；测试线程隔离、主线程值和键释放语义。
- 验证静态/共享、全量 CTest、TSan、ASan/UBSan、格式、导出、安装消费者和动态依赖。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出/安装消费者和动态依赖检查均通过。
