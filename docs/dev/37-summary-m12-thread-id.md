# M12 CThreadId 阶段总结

已完成 CThreadId 首切片：增加 `CThreadId`、`C_THREAD_ID_INVALID`、`c_thread_self()` 和 `c_thread_equal()`。实现使用编译器线程本地变量地址生成进程内线程身份，不调用 pthread 或 Windows 线程 API。

身份只保证在当前进程和线程生命周期内可比较，不用于持久化；线程创建、加入、取消和退出回调留待后续切片。clib 运行时不增加系统线程库依赖，Threads 仅用于线程隔离测试。

验证结果：全量 CTest 224/224、线程相关 TSan 20/20、定向 ASan/UBSan 35/35、格式检查、导出检查和安装消费者通过；`ldd build/libclib.so` 仅显示 libc 与动态加载器。
