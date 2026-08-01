# M9 文本与配置首切片调研：CScanner

> 文档元数据
> - 文件编号：16
> - 文档类型：research
> - 最后更新：2026-08-02
> - 关联需求：M9 Markup、Scanner、Shell、Key File、Bookmark、Option

## 1. 问题与边界

- M9 功能面较大，不能把 GLib 的六组 API 一次性耦合实现。
- 本首切片只研究并实现通用词法扫描器：输入 UTF-8 字节视图，输出带位置的 token；不解析配置语法、不执行 Shell、不引入 locale 或第三方库。
- Shell、Markup、Key File/Bookmark、Option 作为后续独立切片，复用稳定的 token/错误位置契约。

## 2. 当前证据

- 本地 GLib 对照为 `gscanner.h`/`gscanner.c`，覆盖标识符、整数/浮点数、字符串、字符、注释、符号表和错误位置。
- clib 已有 UTF-8 校验、Unicode 属性、字符串视图、动态字符串和错误对象，可满足无 locale 的输入与错误边界。
- 现有项目没有 Scanner 公共 API；不能直接复制 GLib 的可变配置结构和内部哈希表布局。
- 安全边界：输入只读；扫描器不执行代码、不访问文件、不解析环境变量，不依赖系统 ICU/libidn/locale。

## 3. 安全门禁摘要

| 项 | 结论 |
|----|------|
| 风险矩阵初判 | L3 |
| 风险标签 | public-contract, memory, performance-critical, release |
| 命令权限 | C0/C1；提交按项目默认流程执行 |
| 高风险开发门禁 | 是：C 逻辑、公共 API、错误位置和缓冲区边界 |
| 破坏性操作 | 否 |
| 用户已有修改 | 否 |
| 用户确认事项 | 无；沿用“不引入系统依赖、第三方源码仅放 `src/3thrd`”约束 |

## 4. 候选方案

| 方案 | 核心思路 | 优点 | 风险/代价 |
|------|----------|------|-----------|
| A | 固定输入视图、无内部输入复制，token 只返回视图范围；字符串转义按调用方缓冲区解码 | 无额外所有权，适合配置解析和 fuzz | 需要明确 token 生命周期和容量不足语义 |
| B | 复制输入并返回拥有型字符串 token | 使用简单 | 分配多、失败路径复杂，和现有视图优先风格不一致 |
| C | 直接复刻 GLib 可变 scanner/config/symbol scope | 对照 API 多 | 暴露过多历史语义，增加公共 ABI 和内存风险 |

## 5. 推荐结论

- 推荐方案 A：先交付不透明 `CScanner` 与稳定 token 视图，采用 UTF-8/ASCII 明确边界、字节 offset + 1-based line/column 错误位置。
- 首版 token 范围：EOF、错误、标识符、整数、浮点数、字符串、字符和单字节符号；注释默认跳过，支持 `#` 单行与 `/* */` 多行配置。
- 数值解析使用显式 ASCII 规则，不调用 locale 相关函数；溢出、未闭合字符串/注释和非法 UTF-8 均失败并报告首个错误偏移。
- 需要进入 Plan 的约束：无输入复制；token 的文本范围仅借用输入；扫描器不可重入、不可跨线程共享；错误后保持终止状态，避免恢复逻辑吞错。
- 后续验证：表驱动 token 回归、UTF-8/转义/数值边界、错误行列、容量查询、ASan/UBSan、独立头、安装消费、精确导出和全量 CTest。

## 6. 参考资料

- 本地 GLib 对照：`/data/source/glib/glib/gscanner.h`、`/data/source/glib/glib/gscanner.c`
- 项目路线：`docs/dev/3-plan-glib-foundation.md` M9
