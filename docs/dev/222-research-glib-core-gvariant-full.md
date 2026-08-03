# Research：GLib core GVariant 完整类型系统

## 基线

对照 `/data/source/glib/glib` 的 `gvarianttype.h`/`gvariant.h`。GLib 的完整类型集合包括
`b y n q i u x t h d s o g v`，以及 Maybe、Array、Tuple、Dictionary Entry 和 Dictionary。

clib 当前只有 `b d x t s`、Tuple、同质 Array，类型签名只支持基础子集、数组和 Tuple；现有文本/二进制
格式是 clib 自有 canonical 格式，不兼容 GLib wire format。

## 推荐拆分

1. **G1 标量与类型签名**：增加 y/n/q/i/u/h、object-path/signature 的类型表示与校验，扩展类型查询和构造/读取。
2. **G2 Maybe/Variant 包装**：增加空值/子值和 Variant 包装，冻结引用与嵌套深度。
3. **G3 Dictionary/固定数组**：增加 dict-entry/dictionary、key 类型限制、lookup 和固定数组边界。
4. **G4 Builder/Iterator/Canonical**：扩展 builder/iterator、打印/比较/hash 和 clib canonical 编解码。

## 关键契约

- 保留现有 `CVariant` 引用计数和失败输出不变契约；旧 API 的行为不改变。
- 类型签名是拥有型不可变副本；完整签名只接受有限深度/宽度，拒绝 indefinite GLib 类型约束符号。
- object-path 和 signature 先做格式校验；不引入 D-Bus 依赖。
- Dictionary 只允许基本类型 key；Array 必须同质，空数组必须带显式元素类型。
- Variant 的文本/二进制继续使用 clib canonical 格式，不宣称 GLib 二进制兼容。
- 所有新构造失败不泄漏、不接管未成功消费的输入；读取失败不修改输出位置。

## 风险

类型签名、容器所有权、空数组类型和递归限制会影响多个现有模块；每个子步必须独立测试、导出和安装验证。
