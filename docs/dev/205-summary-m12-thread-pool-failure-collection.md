# M12 ThreadPool 全部错误集合总结

## 结果

新增 opt-in `c_thread_pool_new_with_result_collect()` 和 join 后
`c_thread_pool_get_failures()`。收集型线程池按 worker 记录顺序保存全部任务
失败，查询返回调用方拥有的独立 `CError**` 数组；普通 result pool 不增加收集
内存成本。收集节点或查询复制失败返回 `ENOMEM`，不返回不完整集合。

已完成多失败、无失败、独立头、导出和安装消费者回归。普通、ASan/UBSan、TSan
全量 CTest 均为 301/301，Valgrind 10/10，format-check、cppcheck 和
clang-tidy 通过。LSan 仍受当前 ptrace 环境限制，使用
`ASAN_OPTIONS=detect_leaks=0`。
