# M12 CThread 生命周期计划

- 扩展 `CThread`、`CThreadFunc`、`c_thread_new/join/free` 公共 API。
- POSIX 使用 pthread，Windows 使用原生线程句柄；通过 `Threads::Threads` 传递链接依赖。
- 明确未 join 不能 free，重复 join 返回 `EALREADY`，未 join free 返回 `EBUSY`。
- 接入安装包依赖声明、导出和测试；验证全量 CTest、TSan、ASan/UBSan、格式和安装消费者。

执行状态：已完成。全量 CTest、TSan、ASan/UBSan、格式、导出/安装消费者和线程依赖检查均通过。
