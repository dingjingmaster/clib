# Summary：GVariant G2 Maybe 与 Variant 包装

## 完成内容

- 增加 `C_VARIANT_TYPE_MAYBE`、`C_VARIANT_TYPE_VARIANT`，保持既有枚举值顺序。
- 增加强引用构造、空 Maybe、子值读取、Maybe 子类型查询和 64 层包装深度限制。
- 统一 `n_children/get_child/iterator` 对 Maybe/Variant 的 0/1 子值语义。
- 增加 clib 私有文本 `m`/`v` 和二进制 `M`/`V` round-trip；不承诺 GLib wire format。
- 补齐静态/共享测试、导出白名单和安装消费者。

## 验证

定向 Variant、导出和安装消费者 21/21 通过；普通/ASan/UBSan/TSan 全量 CTest 均为 301/301，Valgrind memory 10/10，`git diff --check` 和 format-check 通过。

## 后续

进入 G3 Dictionary Entry/Dictionary、固定数组和类型驱动 lookup；复合类型空 Maybe 签名元数据留待后续扩展。
