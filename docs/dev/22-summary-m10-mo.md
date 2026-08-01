# M10 GNU MO 内存目录阶段总结

## 完成结果

- 新增 GNU MO little/big endian 内存加载和单数/双形式复数查询。
- 全部目录表和字符串范围在加载阶段校验；加载失败保留原对象。
- 未引入 gettext、locale 或文件系统依赖。

## 已知边界

当前不提供 domain 搜索、locale 选择、文件读取、GNU plural 表达式求值或多于两种形式的选择规则。
