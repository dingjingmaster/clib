# M14 Process 运行状态查询总结

## 结果

- 新增 `c_process_is_running(CProcess*)`，支持 POSIX/Windows 非阻塞状态查询。
- 已观察的退出码缓存并与后续 `wait/wait_timeout` 兼容。
- 查询不终止进程、不释放对象、不关闭或消费 stdin/stdout/stderr 管道。
- 已接入公共头、导出检查和安装消费者；不新增线程或第三方运行时依赖。

## 验证

- Linux 全量 CTest：265/265。
- Process 静态/共享、导出/安装消费者：通过。
- ASan/UBSan/TSan 静态/共享 Process：各 2/2 通过。
- Valgrind 静态/共享 Process：通过，无主测试内存错误。
- cppcheck、clang-tidy、clang-format：通过。
- Windows、macOS、Android：按当前任务范围暂未执行。
