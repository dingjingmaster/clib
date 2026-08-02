# M12 CAsyncQueue 阶段总结

已完成 CAsyncQueue 首切片：增加 `CAsyncQueue`、`c_async_queue_new()`、`c_async_queue_free()`、`c_async_queue_push()`、`c_async_queue_try_pop()`、`c_async_queue_pop()`、`c_async_queue_close()`、`c_async_queue_is_closed()` 和 `c_async_queue_length()`。实现复用已有 `CQueue` 的拥有型元素管理，并使用 `CSpinLock` 保护 push、try_pop、pop、close 和 length 的短临界区；`pop` 使用原子自旋等待，关闭后空队列返回 false。

本切片明确不提供阻塞等待、关闭、取消或析构期间并发访问；释放队列前必须停止其他访问者。clib 运行时不链接 pthread，Threads 仅用于并发测试。

验证结果：全量 CTest 218/218、TSan 10/10、定向 ASan/UBSan 25/25、格式检查、导出检查和安装消费者通过；`ldd build/libclib.so` 仅显示 libc 与动态加载器。
