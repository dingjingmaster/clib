# M7 Unicode Grapheme_Cluster_Break Plan

## 路由结论

- 需求级别：L3
- 风险标签：public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 最小修改边界

- `src/core/unicode.h`：增加枚举和公共查询声明。
- `src/core/unicode.c`：增加范围表类型、Unicode 17.0.0 数据接线和二分查询实现。
- `src/core/generated/unicode-grapheme-break-ranges.h`：新增静态范围数据；不覆盖既有数据文件。
- `tests/test-unicode.c`、`tests/check-exports.cmake`、`tests/headers/unicode.c`：增加正反例、独立头和导出覆盖。
- `CMakeLists.txt`、`cmake/install.cmake`：仅在需要时接线生成/安装的公共头或数据文件。
- `docs/dev/modules/core.md`、`docs/dev/README.md` 及本任务 Summary：记录稳定契约、验证和剩余风险。

## 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | Research/Plan 固化 Unicode 17.0.0 数据来源和 API 边界 | 文档审查、数据版本确认 | 完成 |
| 2 | 增加 Grapheme_Cluster_Break 枚举、范围表和查询 | Unicode 定向测试、边界与默认值测试 | 完成 |
| 3 | 接线公共消费、导出和文档 | 全模块 CMake/CTest、独立头、安装消费者、导出检查 | 完成 |

## 验收标准

- 所有 12 个 Unicode 17.0.0 Grapheme_Cluster_Break 类别可查询。
- 未覆盖码点稳定返回 `OTHER`，查询不分配、不读取外部内存。
- C99/C++ 头文件消费、静态/动态库、精确导出和安装消费通过。
- 记录 Linux 验证结果及非 Linux 平台未覆盖风险。
