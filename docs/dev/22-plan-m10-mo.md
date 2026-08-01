# M10 GNU MO 内存目录计划

- 新增不透明 `CMoCatalog`，加载失败保持旧目录不变。
- 校验 magic、revision、表范围、字符串结尾和 plural 内嵌 NUL。
- 提供单数和双形式复数查询，结果由 clib 分配并由调用方 `c_free()` 释放。
- 接入聚合头、安装、导出、独立头、双构建、全量测试和 sanitizer。
