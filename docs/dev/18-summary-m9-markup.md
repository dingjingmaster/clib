# M9 Markup 回调解析阶段总结

> 文档元数据
> - 文件编号：18
> - 文档类型：summary
> - 完成日期：2026-08-02
> - 关联调研：[18-research-m9-markup.md](18-research-m9-markup.md)
> - 关联计划：[18-plan-m9-markup.md](18-plan-m9-markup.md)

## 完成结果

- 新增 `c_markup_parse()` 回调解析器，支持 UTF-8、元素嵌套、属性、文本、注释、CDATA 和处理指令。
- 新增 `c_markup_escape_text()`，支持五种预定义实体的安全转义和容量查询。
- 接入聚合头、安装、静态/共享构建、独立头和精确导出；不引入系统解析器或第三方依赖。

## 验证

- Markup 静态/共享、独立头、导出和安装消费通过。
- 全量 Linux CTest 173/173 通过。
- ASan/UBSan Markup 静态定向 1/1 通过。
- 格式检查和动态库依赖检查通过。

## 已知边界

- 这是 XML-like 回调解析器，不是完整 XML 解析器；不处理 DTD、外部实体、Schema 或实体反向解码。
