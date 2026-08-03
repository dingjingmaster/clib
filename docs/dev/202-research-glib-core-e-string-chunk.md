# GLib core E.3 `CStringChunk` 调研

## 路由结论

- 需求级别：L3
- 风险标签：memory, lifecycle, public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 结论

新增不透明 `CStringChunk` 作为单一所有者的字符串池。字符串按需写入固定
容量块；当前块空间不足时追加新块，已有块不移动，因此已返回的字符串借用
指针在 chunk 释放前保持稳定。

## 契约

- `c_string_chunk_new()` 创建空池；块容量为 0 时使用稳定默认值，实际块按
  首次插入按需分配。
- `insert()` 和 `insert_length()` 复制输入并返回 chunk 持有的 NUL 终止字符串
  借用值；允许内嵌 NUL，不去重，不验证 UTF-8。
- 释放 chunk 会一次性释放所有块和字符串；释放后所有返回指针失效。
- 插入失败返回 NULL 并设置 `errno`；chunk 已有内容、已返回指针和所有权不变。
- chunk 内容修改不承诺并发安全；不同 chunk 可由不同线程独立使用；实现不引入
  锁、全局状态或外部依赖。

## 排除项

不实现删除、单字符串释放、字符串去重、引用计数、序列化、按 Unicode 编辑或
跨 chunk 指针转移。需要独立生命周期的文本继续使用 `CString`/`CRefString`。
