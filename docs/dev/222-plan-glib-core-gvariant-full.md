# Plan：GLib core GVariant 完整类型系统

## 路由结论

- 需求级别：L3
- 风险标签：`public-contract, memory, concurrency, release`
- 记录级别：独立文档
- 验证范围：Variant 定向、全量 CTest、ASan/UBSan、Valgrind、导出、安装和格式；涉及共享对象生命周期时增加 TSan

## 执行步骤

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| G1 | 标量类型 y/n/q/i/u/h、object-path/signature 类型签名、构造/读取/类型查询 | Variant 静态/共享、类型签名向量、导出/安装、ASan/UBSan/Valgrind | 完成 |
| G2 | Maybe 与 Variant 包装、引用和嵌套深度限制 | 空值/嵌套/失败所有权、fuzz、全量 CTest、Sanitizer | 完成；详见 223 Research/Plan |
| G3 | Dictionary Entry/Dictionary、固定数组和 lookup | key 类型、空容器、lookup、迭代、失败原子性 | 完成；详见 224 Research/Plan |
| G4 | Builder/Iterator/比较/hash/打印与 canonical 编解码扩展 | round-trip、非法输入、深度/宽度限制、全量发布门禁 | 进行中；详见 225 Research/Plan |

## G1 最小边界

- 在现有 `CVariantType` 中增加新类型，不改变已有枚举值顺序。
- 在 `CVariantTypeSpec` 中支持单字节标量签名、object-path `o` 和 signature `g`；暂不接受 `* ? r` 等 indefinite 类型。
- 增加 `uint8/int16/uint16/int32/uint32/int32 handle` 的构造、读取和精确类型检查。
- object-path 校验采用 D-Bus 格式的纯字符串规则；signature 校验复用类型签名解析，不访问 D-Bus。
- 扩展现有 clib canonical 文本/二进制编解码；格式版本字段若必要必须保持旧数据可读。
- 失败保持输出参数不变，输入所有权只在构造成功后转移。

## 禁止事项

- 不修改既有 Variant API 的所有权或错误语义。
- 不引入 GLib/GIO/D-Bus/第三方运行时依赖。
- 不把 GLib wire format、内部布局或 varargs format string API 作为本步目标。

## 完成门禁

G1 通过定向和全量验证后单独提交；随后更新本文件状态和模块/索引，再进入 G2。
