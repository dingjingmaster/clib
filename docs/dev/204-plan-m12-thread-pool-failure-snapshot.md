# M12 ThreadPool 运行中失败快照计划

## 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| 1 | 冻结运行中快照返回值、错误副本和并发线性化语义 | Research 与模块契约审查 | 完成 |
| 2 | 新增 `c_thread_pool_get_failure_snapshot()`，复用首个失败存储 | C99 编译、错误所有权审查 | 完成 |
| 3 | 补充运行中失败、无失败、参数和 C++/独立头覆盖 | ThreadPool 静态/共享、头文件和安装消费者 | 完成 |
| 4 | 更新矩阵、core 文档、索引和 Summary | 文档一致性检查 | 完成 |
| 5 | 执行普通、ASan/UBSan、TSan、Valgrind、format 和 analyze | 发布验证门禁 | 完成 |

## 最小修改边界

- 修改 `src/core/thread-pool.h/.c`、线程池测试和导出白名单。
- 不修改旧回调、旧构造、join/free 语义，不引入错误集合或新的线程同步对象。
- 接入聚合头、安装消费者和 C++ 头测试；不修改 `AGENTS.project.md`。
