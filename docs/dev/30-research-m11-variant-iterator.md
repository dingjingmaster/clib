# M11 Variant Iterator 调研

Variant 是不可变复合值，Iterator 首切片只需要顺序访问 Tuple/Array 子值。迭代器持有父值引用，避免调用方提前释放父值；`next()` 返回子值新引用，结束时不修改子值输出。首版不支持修改、反向移动、格式字符串或序列化。
