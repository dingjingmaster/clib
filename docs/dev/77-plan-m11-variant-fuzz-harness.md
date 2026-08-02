# M11 Variant 独立 fuzz harness 计划

## 路由结论

- 需求级别：L3。
- 风险标签：`memory, security, public-contract, release`。
- 验证范围：模块或关键链路。

## 执行清单

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 补充 Variant 文本/二进制规范向量与边界语料 | Variant 定向测试 | 完成 |
| 2 | 增加独立 deterministic fuzz harness 和静态/共享 CTest 目标 | fuzz harness、构建 | 完成 |
| 3 | 接入导出/安装不变性、模块文档和路线索引 | 全量 CTest、文档检查 | 完成 |
| 4 | 执行 ASan/UBSan/TSan、Valgrind、cppcheck、clang-tidy 并提交 | 发布门禁 | 完成 |

已知不修改：不新增公共 API，不引入 libFuzzer 或其他第三方运行时，不修改
Variant 所有权和序列化格式，不修改 `AGENTS.project.md`。

执行状态：已完成。
