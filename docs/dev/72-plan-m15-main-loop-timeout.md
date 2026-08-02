# M15 MainLoop 有界运行计划

## 路由结论

- 需求级别：L3。
- 风险标签：`public-contract, concurrency, system, lifecycle, release`。
- 验证范围：模块或关键链路。
- 记录级别：独立文档。

## 最小修改边界

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 增加 `c_main_loop_run_timeout()` 公共声明和单调截止时间实现 | MainLoop 静态/共享测试 | 完成 |
| 2 | 覆盖空 Loop 超时、零超时、quit 成功和连续任务不重置总预算 | 定向回归、TSan | 完成 |
| 3 | 更新导出检查、M15 模块文档、路线索引和本任务文档 | 导出、安装消费者、格式检查 | 完成 |
| 4 | 执行 ASan/UBSan、TSan、全量 CTest、动态依赖检查并提交 | 模块或关键链路验证 | 进行中 |

已知不修改：不改变 `c_main_loop_run()`、quit/free 和 Context 生命周期；不增加线程、取消或第三方依赖；不修改 `AGENTS.project.md` 与无关模块。

执行状态：已完成。MainLoop 关键链路 sanitizer、全量 CTest、导出和安装消费者验证均通过。
