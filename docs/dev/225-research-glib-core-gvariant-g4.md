# Research：GVariant G4 Builder、Iterator、比较/hash/打印与 canonical

## 结论

G1–G3 已形成不可变 Variant 值和引用访问基础，但 Builder 仍只支持 Tuple/Array，Iterator 只暴露子值，比较/hash/打印尚未形成公共契约。G4 拆分为互不掩盖的 API 切片，继续保持旧 ABI 和 clib 私有序列化格式。

## 冻结契约

- Builder 新 API 只追加枚举和函数，不改变既有 `c_variant_builder_add/end` 的引用语义；失败不清空 Builder。
- Iterator 对所有容器保持强引用；结束时 `hasChild=false` 且不修改调用方输出子值。
- `c_variant_equal` 只比较完整类型和值；Dictionary 顺序不影响相等，Array/Fixed Array 类型不同则不相等。
- `c_variant_hash` 在相等值之间稳定；不承诺跨进程、跨版本或 GLib hash 数值兼容。
- `c_variant_compare` 只接受相同可比较标量类型和字符串类型；不支持容器排序，类型不匹配返回错误。
- `c_variant_print` 返回调用方拥有的 UTF-8 字符串；输出是诊断格式，不是 GLib print 兼容承诺。
- canonical 编解码继续拒绝超出 64 层、尺寸溢出和尾随字节；错误偏移保持已有语义。

## 暂不实现

GLib varargs format string、GLib wire format、跨版本 hash 保证、排序 Dictionary 和第三方运行时依赖。
