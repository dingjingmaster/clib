# M12 CThreadPool 计划

- 增加 `CThreadPool`、`CThreadPoolFunc` 和 `new/push/close/join/free` 公共 API。
- 复用 CThread 与 CAsyncQueue，固定 worker 数并在 close 后 drain 队列。
- 明确未 join 不能 free；不加入取消、动态扩容、优先级或返回值契约。
- 接入安装、导出和独立头测试；验证全量 CTest、TSan、ASan/UBSan、格式和安装消费者。

执行状态：已完成。全量 CTest、线程相关 TSan、定向 ASan/UBSan、格式、导出和安装消费者验证均通过。
