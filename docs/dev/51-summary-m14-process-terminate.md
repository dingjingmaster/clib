# M14 进程终止阶段总结

已完成 `c_process_terminate()`：POSIX 使用 `SIGTERM`，Windows 使用平台终止 API；终止后仍需 wait，再允许 free，未引入第三方源码。

验证结果：全量 CTest 254/254；进程、导出和安装消费者 TSan 5/5、ASan/UBSan 5/5 通过；格式检查通过。
