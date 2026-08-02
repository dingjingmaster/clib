# M11 Variant 序列化调研

当前 Variant 类型集合没有既有线协议，因此首切片采用 clib 自有 canonical 表示，不引入 JSON、GLib 或系统序列化依赖。文本格式使用显式类型标签和长度前缀：`b0/b1`、`i<signed>`、`u<unsigned>`、`s<length>:<UTF-8>`、`t<count>{...}`、`a<count>{...}`。二进制格式使用 `CVB1` 头、单字节类型标签、小端定宽整数、uint64 长度/数量和递归子值。

解析限制最大嵌套深度，失败返回错误偏移且不产生部分 Variant；序列化结果使用 clib 分配，调用方通过 `c_free()` 释放。首版不提供文件读写、类型签名、canonical 跨版本兼容承诺或 fuzz 专项入口。
