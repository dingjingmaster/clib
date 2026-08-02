# M12 COnce 阶段总结

已完成 COnce 首切片：增加 `COnce`、`COnceFunc`、`C_ONCE_INIT`、`c_once_init()` 和 `c_once_call()` 公共 API。实现复用内部平台原子适配，以 0/1/2 状态机保证并发调用下回调只执行一次；执行中的其他调用等待完成状态，完成后按顺序一致性读取初始化结果。递归调用同一 once 会阻塞，初始化期间不允许并发调用 `c_once_init()`。

已接入静态/共享库、聚合头、安装头、导出符号和独立头测试；竞争测试覆盖多线程并发、重复调用和重新初始化。clib 运行时不链接 pthread，Threads 仅用于测试。

验证结果：全量 CTest 215/215、TSan 7/7、定向 ASan/UBSan 22/22、格式检查、导出检查和安装消费者通过；`ldd build/libclib.so` 仅显示 libc 与动态加载器。
