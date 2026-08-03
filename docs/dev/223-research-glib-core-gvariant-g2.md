# Research：GVariant G2 Maybe 与 Variant 包装

## 结论

现有 `CVariant` 以引用计数和子值引用表达 Tuple/Array，适合以同样的拥有引用模型增加 Maybe/Variant 包装。G2 不重排既有枚举值，不改变既有构造函数的输入所有权，也不引入 GLib/D-Bus 运行时依赖。

## 冻结契约

- `c_variant_new_maybe(child)` 和 `c_variant_new_variant(child)` 均复制一个强引用；调用者始终保留自己的引用，构造失败时输入不变。
- `c_variant_new_maybe_empty(child_type)` 创建空 Maybe；`child_type` 只接受当前已实现的单值类型和嵌套 Maybe/Variant，复合类型空值留给 G3 的签名元数据扩展。
- `c_variant_get_maybe()`、`c_variant_get_variant()` 返回新引用；空 Maybe 将输出置为 `NULL` 并成功返回，错误时不修改输出。
- Maybe/Variant 的 `n_children/get_child/iterator` 语义分别是 0/1 和 1 个子值；空 Maybe 没有子值。
- 包装深度上限为 64；超过上限返回 `EOVERFLOW`，且不取得输入引用。
- 包装类型只在同一对象内跨线程共享引用安全；不新增内部锁，不承诺并发修改（对象不可变）。
- 文本/二进制使用 clib 私有 `m`/`M`、`v`/`V` 标签，只承诺 clib round-trip，不承诺 GLib wire format。

## 暂不实现

空 Maybe 的任意复合子类型、D-Bus 完整签名元数据、Dictionary/固定数组和类型驱动 Builder 归入 G3/G4。
