# M14 多调用者进程等待总结

## 完成内容

- 新增 `c_process_wait_shared()`，允许多个调用者并发等待同一 `CProcess`。
- 使用进程私有 mutex/condition 保证只有一个线程执行平台回收，其他线程复用同一退出码；失败不污染成功等待状态。
- 保持旧 `wait`、`wait_timeout`、`is_running` 的串行契约，并补充静态/共享库导出和并发进程测试。

## 验证

普通、ASan/UBSan、TSan 全量 CTest 均为 301/301；Valgrind MemCheck 为 10/10；
format-check、cppcheck-check 和 analyze 通过。clang-tidy-check 在当前工具链执行时
输出既有警告但未报告本次修改的错误，完整结果以工具链日志为准。
