# M11 Variant Builder 计划

- 提供 Tuple/Array 两种 Builder 类型。
- `add()` 增加子值引用；Array 模式即时拒绝混合类型。
- `end()` 成功后清空暂存引用并返回不可变值；失败保留 Builder 内容。
- 验证重复引用、Builder 复用、混合类型拒绝、全量和 sanitizer。
