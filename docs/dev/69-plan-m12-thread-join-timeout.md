# M12 线程超时等待计划

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 最小修改边界

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 扩展内部 POSIX/Windows condition 等待适配，支持毫秒超时结果 | 静态审查、严格构建、格式检查 | 完成 |
| 2 | 为 `CThread` 增加完成状态、`c_thread_join_timeout()` 公共声明和实现 | 线程静态/共享测试、超时后再 join 回归 | 完成 |
| 3 | 更新导出检查、M12 模块文档、路线索引和本任务文档 | 导出、安装消费者、文档一致性检查 | 完成 |
| 4 | 执行线程关键链路 sanitizer、全量 CTest、动态依赖检查并提交 | ASan/UBSan、TSan、CTest、ldd、git diff --check | 完成 |

已知不修改：不改变 `c_thread_join()`、`c_thread_free()` 的既有行为；不增加取消/终止 API；不引入第三方源码或系统依赖库；不修改用户规则和无关模块。

执行状态：已完成。线程关键链路 sanitizer、全量 CTest、导出和安装消费者验证均通过。
