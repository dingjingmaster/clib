# M12 ThreadPool 任务优先级计划

## 路由结论

- 需求级别：L3。
- 风险标签：`concurrency, lifecycle, memory, public-contract, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 最小修改边界

- `src/core/thread-pool.h/.c`：新增 priority push，替换线程池内部队列为私有
  排序队列，保持现有生命周期 API。
- `tests/test-thread-pool.c`：增加优先级、FIFO、关闭和取消回归。
- `tests/check-exports.cmake`：登记新导出符号。
- core 模块、开发概览、索引和本任务文档：记录稳定契约与验证结果。

不修改：`CAsyncQueue` 公共 API、worker 回调签名、公共对象布局、平台线程适配、
第三方源码、`AGENTS.project.md`。

## 执行清单

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 实现私有线程池优先队列和 priority push | 编译、定向线程池测试 | 完成 |
| 2 | 覆盖优先级排序、FIFO、取消和旧 API 兼容 | 静态/共享 CTest | 完成 |
| 3 | 接入导出、安装、模块文档和索引 | 全量 CTest、导出/安装消费者 | 完成 |
| 4 | 执行 sanitizer、Valgrind、静态分析并提交 | 关键链路发布门禁 | 完成 |

执行状态：已完成。Linux 全量 CTest 265/265，线程池静态/共享、导出/安装、
ASan/UBSan/TSan、Valgrind、cppcheck、clang-tidy 和 clang-format 均通过。
