# M12 CAsyncQueue 计划

- 增加 `CAsyncQueue`、`new/free/push/try_pop/pop/close/is_closed/length` 公共 API。
- 使用已有 `CQueue` 管理元素和平台 mutex/condition 保护访问，`pop` 使用条件等待；通过 CMake `Threads::Threads` 传递平台线程依赖。
- 接入聚合头、构建、安装、导出和独立头测试；测试并发生产者、空队列和全部元素回收。
- 验证静态/共享、全量 CTest、TSan、ASan/UBSan、格式、导出、安装消费者和动态依赖。

执行状态：已完成。队列已从忙等首切片升级为条件变量等待，并通过全量 CTest、TSan、ASan/UBSan、格式、导出/安装消费者和动态依赖检查。
