# M12 ThreadPool 运行中失败快照总结

## 结果

新增 `c_thread_pool_get_failure_snapshot()`，允许在 result pool 尚未 close/join
时读取已由 worker 记录的首个任务失败。接口返回独立 `CError` 副本，不清除状态，
不改变旧回调、join/free、取消和任务所有权语义；全部错误集合仍未实现。

已完成聚合头、独立头、安装消费者、共享库导出和运行中失败回归。普通、
ASan/UBSan、TSan 全量 CTest 均为 301/301，Valgrind 10/10，format-check、
cppcheck 和 clang-tidy 通过。LSan 仍受当前 ptrace 环境限制，使用
`ASAN_OPTIONS=detect_leaks=0`。
