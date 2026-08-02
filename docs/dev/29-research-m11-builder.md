# M11 Variant Builder 调研

Builder 首切片只负责把已存在的 Variant 引用收集为 Tuple 或同质 Array，并在 `end()` 时生成不可变值。Builder 可重复使用，失败时保留已收集内容，避免引入格式字符串和隐式类型推断。
