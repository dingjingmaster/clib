# M11 Variant Array 计划

- 增加同质 Array 构造和复用 Tuple 的数量/子值访问 API。
- 构造阶段先校验空值与类型一致性，再持有子值引用。
- 失败时释放已持有引用；释放数组时逐项 unref。
- 覆盖混合类型拒绝、空数组、索引和 sanitizer。
