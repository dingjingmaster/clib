# Research：GVariant G3 Dictionary、固定数组与 lookup

## 结论

现有 Array 只保存子值枚举类型，空 Array 无法表达元素签名，且 Dictionary 需要键值类型和 Entry 结构。因此 G3 增加独立 Dictionary Entry/Dictionary/Fixed Array 类型，不重解释既有 Array 的 ABI 或空值语义。

## 冻结契约

- `c_variant_new_dict_entry(key, value)` 取得 key/value 强引用；key 只接受当前标量、字符串、object-path 和 signature 类型，拒绝容器和浮点 NaN 参与 lookup。
- Dictionary 由同质 Entry 组成；空 Dictionary 通过显式 key/value 类型签名创建，非空构造验证每个 Entry 的 key/value 类型一致。
- Fixed Array 与 Array 共享子值访问和迭代语义，但独立类型值；构造要求所有元素类型一致，允许显式元素类型创建空值。
- lookup 只返回新引用；未找到是成功返回并输出 NULL，参数错误/类型错误不修改输出。
- 所有构造函数失败保持输入引用不变；对象不可变，引用计数规则与现有 Tuple/Array 相同。
- 复合签名深度上限 64；本步不实现 GLib wire format，继续使用 clib canonical 编解码扩展。

## 暂不实现

排序比较、哈希表缓存、任意复合键和类型驱动 Builder 留给 G4；不引入第三方运行时。
