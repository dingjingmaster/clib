# M9 CScanner 首切片开发计划

> 文档元数据
> - 文件编号：16
> - 文档类型：plan
> - 最后更新：2026-08-02
> - 关联调研：[16-research-m9-scanner.md](16-research-m9-scanner.md)

## 1. 目标与成功标准

- 新增不透明 `CScanner`，对 UTF-8 输入视图进行无输入复制的词法扫描。
- 覆盖 EOF、错误、标识符、整数、浮点数、字符串、字符和单字节符号；默认跳过空白及 `#`/`/* */` 注释。
- 每个 token 提供类型、输入字节范围和 1-based 行列；非法 UTF-8、溢出、未闭合字符串/注释返回明确错误位置。
- 完成独立头、聚合头、安装、精确导出、静态/共享消费和 Linux 发布验证；不引入系统依赖。

## 2. 修改边界

- 允许文件：`src/core/scanner.h/.c`、`src/clib.h`、`CMakeLists.txt`、安装/导出接线、`tests/test-scanner.c`、独立头/消费测试、`docs/dev/modules/core.md`、`docs/dev/README.md`。
- 不实现：Shell、Markup、Key File、Bookmark、Option、符号表、文件 I/O、locale 数值解析和输入复制缓存。
- 不修改既有 UTF-8、字符串、错误对象行为；仅复用现有只读校验和错误语义。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵结论 | L3 |
| 风险标签 | public-contract, memory, performance-critical, release |
| 验证范围 | 受影响套件、静态/共享、安装消费、导出、ASan/UBSan、全量 CTest |
| 记录级别 | 独立文档 |
| 高风险开发门禁 | 是：公共 C API、UTF-8/缓冲区/数值边界 |
| 破坏性操作 | 否 |
| 用户确认事项 | 无；不引入系统依赖 |
| 止损方案 | 每个步骤独立验证；失败停在当前提交，不覆盖既有实现 |

## 4. 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|------|----------|----------|------|
| 1 | 固化 token、位置、错误和生命周期 API | 头文件契约审查、RED 测试 | 进行中 |
| 2 | 实现空白/注释、标识符、ASCII 符号和 UTF-8 边界 | 定向 scanner 测试、ASan/UBSan | 待开始 |
| 3 | 实现整数、浮点、字符串/字符转义和容量语义 | 表驱动边界测试、错误偏移测试 | 待开始 |
| 4 | 接入聚合头、安装、导出、C++ 消费和文档 | format-check、安装消费者、exports | 待开始 |
| 5 | 执行发布门禁并完成 Summary | 全量 CTest、Sanitizer、依赖检查 | 待开始 |

## 5. 验证计划

- 基础验证：格式、静态/共享构建、独立头、聚合头、安装消费、精确导出。
- 高风险验证：非法 UTF-8、最大整数/浮点边界、反斜杠转义、未闭合结构、行列溢出和空输入。
- 验证环境：Linux，`BUILD_TESTING=ON`、`CLIB_BUILD_EXAMPLES=ON`；不使用系统字符集/正则依赖。
- 不可执行验证项：Windows、macOS、Android 实际工具链；Valgrind 若缺失不记为通过。
- 残余风险：首切片不提供完整 GLib Scanner 兼容性；后续解析器需另行定义语法与错误模型。
