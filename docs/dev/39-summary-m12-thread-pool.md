# M12 CThreadPool 阶段总结

已完成 `CThreadPool` 首切片：固定数量 worker 从条件变量版 `CAsyncQueue` 取任务，`close` 拒绝新任务、唤醒等待者并 drain 已入队任务，`join` 等待全部 worker 退出，之后才允许 `free`。本切片不提供取消、动态扩容、优先级、任务返回值或异常传播。

验证结果：全量 CTest 227/227、线程相关 TSan 23/23、定向 ASan/UBSan 38/38、格式检查、导出检查和安装消费者通过；当前 Linux `ldd build/libclib.so` 仅显示 libc 与动态加载器。
