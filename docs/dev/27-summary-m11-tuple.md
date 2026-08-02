# M11 Variant Tuple 阶段总结

新增不可变 Tuple Variant，支持拥有子值引用、数量查询和按索引返回新引用；空子值和越界访问返回 `EINVAL`，未引入系统依赖。
