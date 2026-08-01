# M9 Markup 回调解析调研

> 文档元数据
> - 文件编号：18
> - 文档类型：research
> - 最后更新：2026-08-02
> - 关联需求：M9 Markup 文本解析

## 1. 边界与证据

- 本地 GLib `gmarkup.h/.c` 采用回调式 XML-like 解析；其定位不是完整 XML 处理器。
- clib 首切片支持 UTF-8 输入、元素嵌套、属性、文本、注释、CDATA、处理指令和转义输出。
- 明确不支持 DTD、外部实体、文件流、网络访问、Schema、完整 XML 兼容或系统解析器依赖。

## 2. 推荐方案

- 使用 `CMarkupParser` 回调表和 `c_markup_parse()` 一次性解析只读视图；回调收到输入内借用切片。
- 使用 `c_markup_escape_text()` 生成安全文本，容量不足返回 `ERANGE` 并报告所需字节数。
- 错误只返回首个字节偏移；非法 UTF-8 使用 `EILSEQ`，结构错误使用 `EINVAL`。

## 3. 风险门禁

| 项 | 结论 |
|----|------|
| 风险矩阵 | L3 |
| 风险标签 | public-contract, memory, security, release |
| 验证范围 | 嵌套/属性/回调、错误位置、转义、静态/共享、安装、导出、Sanitizer、全量 CTest |
| 用户确认 | 无；不引入系统依赖 |
