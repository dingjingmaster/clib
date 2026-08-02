#M14 进程环境传递阶段总结

已完成 `c_process_spawn_with_environment ()`：调用方可传入以 `NULL` 结尾的 `KEY =
    VALUE` 数组启动子进程；传入 `NULL` 时继承当前环境。POSIX 使用 `execve ()`，Windows
    构造 `CreateProcessA ()` 所需的环境块；未引入第三方源码或系统运行时依赖。

    验证结果：全量 CTest 254 /
    254；进程、导出和安装消费者 TSan 5 / 5、ASan / UBSan 5 / 5 通过；格式检查通过。
