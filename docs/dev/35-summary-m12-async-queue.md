# M12 CAsyncQueue 阶段总结

已完成 CAsyncQueue：增加 `CAsyncQueue`、`c_async_queue_new()`、`c_async_queue_free()`、`c_async_queue_push()`、`c_async_queue_try_pop()`、`c_async_queue_pop()`、`c_async_queue_close()`、`c_async_queue_is_closed()` 和 `c_async_queue_length()`。实现复用已有 `CQueue` 的拥有型元素管理，并使用平台 mutex/condition 保护 push、try_pop、pop、close 和 length；`pop` 在空队列上条件等待，关闭会唤醒等待者并在 drain 后返回 false。

本切片提供阻塞等待和关闭语义，但不提供取消或析构期间并发访问；释放队列前必须停止其他访问者。平台线程依赖通过 CMake `Threads::Threads` 传递。

验证结果：本轮相关全量 CTest 227/227、线程相关 TSan 23/23、定向 ASan/UBSan 38/38、格式检查、导出检查和安装消费者通过；当前 Linux `ldd build/libclib.so` 仅显示 libc 与动态加载器。
