# M11 Variant 基础值调研

参考本地 GLib `GVariant` 的不可变值与引用计数契约，首切片先固定基础标量 ABI：布尔、int64、uint64、UTF-8 字符串、类型查询和引用生命周期。复合值、Builder、Iterator 和序列化另行拆分。
