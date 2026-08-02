# M14 Process 运行状态查询计划

## 路由结论

- 需求级别：L3。
- 风险标签：`system, lifecycle, public-contract, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 执行清单

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 增加运行状态查询和退出码缓存 | 进程定向测试 | 完成 |
| 2 | 覆盖运行中、已退出、wait/terminate 兼容 | 静态/共享 CTest | 完成 |
| 3 | 接入导出、安装、模块文档和索引 | 全量 CTest、导出/安装消费者 | 完成 |
| 4 | 执行 sanitizer、Valgrind、静态分析并提交 | 关键链路发布门禁 | 完成 |

执行状态：已完成。Linux 全量 CTest 265/265，进程静态/共享、导出/安装、
ASan/UBSan/TSan、Valgrind、cppcheck、clang-tidy 和 clang-format 均通过。
