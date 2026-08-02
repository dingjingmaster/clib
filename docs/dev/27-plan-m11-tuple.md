# M11 Variant Tuple 计划

- 增加 Tuple 类型、构造、子值数量和按索引取值 API。
- 构造阶段逐项增加引用；遇到空子值或分配失败时回滚已增加的引用。
- Tuple 释放时逐项 unref，取值返回新引用。
- 验证空 Tuple、重复子值、越界、失败路径、全量和 sanitizer。
