# M7 Unicode Grapheme Iterator Plan

## 路由结论

- 需求级别：L3
- 风险标签：public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 最小修改边界

- `src/core/utf8.h/.c`：新增 `c_utf8_grapheme_next()`，复用现有 UTF-8 解码和 Unicode 属性查询。
- `tests/test-utf8.c`、`tests/check-exports.cmake`：增加边界规则、错误路径和导出测试。
- `README.md`、`docs/dev/modules/core.md`、`docs/dev/README.md`：记录 API 契约、验证和后续 GB9c 数据切片边界。

## 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 固化规则边界与错误语义 | Research/Plan 审查 | 完成 |
| 2 | 实现无分配下一字素簇边界 | 定向 UTF-8 测试、规则样例 | 完成 |
| 3 | 接线导出、文档并执行模块验证 | 格式、构建、CTest、安装消费者 | 完成 |
