# Summary：GVariant G1 标量与类型签名

## 完成内容

- 增加 byte、int16、uint16、int32、uint32、handle 的构造、读取和类型枚举。
- 增加 object-path 与 signature 的纯字符串校验、构造和读取。
- 扩展类型签名解析，覆盖 G1 标量及 `o`/`g`。
- 扩展 clib 自有 canonical 文本/二进制 round-trip；不承诺 GLib wire format。
- 补齐独立头、导出白名单、静态/共享测试和安装消费者验证。

## 验证

Variant 相关定向测试、导出检查和安装消费者 21/21 通过；普通、ASan/UBSan、TSan 全量 CTest 均为 301/301，Valgrind memory 标签 10/10，`git diff --check` 和 format-check 通过。

## 后续

进入 222 G2：Maybe 与 Variant 包装；G3 Dictionary/固定数组和 G4 canonical 高级能力仍未实现。
