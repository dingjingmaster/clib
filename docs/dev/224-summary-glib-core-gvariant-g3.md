# Summary：GVariant G3 Dictionary、固定数组与 lookup

## 完成内容

- 增加 DictEntry、Dictionary、Fixed Array 类型和强引用构造。
- 增加空 Dictionary/Fixed Array 的当前标量类型元数据。
- 增加键类型校验、只读 lookup、未命中 NULL 输出和新引用返回。
- 扩展 clib 文本/二进制 canonical round-trip；不承诺 GLib wire format。
- 补齐静态/共享测试、导出白名单和安装消费者。

## 验证

Variant、导出和安装消费者定向 21/21 通过；普通/ASan/UBSan/TSan 全量 CTest 均为 301/301，Valgrind memory 10/10，`git diff --check` 和 format-check 通过。

## 后续

完成 G3.3 发布门禁后进入 G4 Builder/Iterator/比较/hash/打印增强。
