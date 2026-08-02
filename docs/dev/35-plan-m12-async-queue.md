# M12 CAsyncQueue 计划

- 增加 `CAsyncQueue`、`new/free/push/try_pop/pop/close/is_closed/length` 公共 API。
- 使用已有 `CQueue` 管理元素和 `CSpinLock` 保护短临界区，`pop` 使用原子自旋等待；不向 clib 运行时增加 pthread 或其他系统库。
- 接入聚合头、构建、安装、导出和独立头测试；测试并发生产者、空队列和全部元素回收。
- 验证静态/共享、全量 CTest、TSan、ASan/UBSan、格式、导出、安装消费者和动态依赖。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出/安装消费者和动态依赖检查均通过。
