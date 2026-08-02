# M12 CThread 生命周期阶段总结

已完成 CThread 生命周期首切片：增加 `CThread`、`CThreadFunc`、`c_thread_new()`、`c_thread_join()` 和 `c_thread_free()`。POSIX 使用 pthread，Windows 使用原生线程句柄；线程入口为无返回值回调，线程对象必须成功 join 后才能 free，重复 join 返回 `EALREADY`，未 join free 返回 `EBUSY`。

通过 CMake `Threads::Threads` 将平台线程依赖传递给 clib 目标和安装消费者；未加入取消、超时、线程属性或线程返回值契约。

验证结果：全量 CTest 224/224、线程相关 TSan 20/20、定向 ASan/UBSan 35/35、格式检查、导出检查和安装消费者通过；`ldd build/libclib.so` 在当前 Linux 环境仅显示 libc 与动态加载器。
