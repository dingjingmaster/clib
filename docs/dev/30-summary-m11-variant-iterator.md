# M11 Variant Iterator 阶段总结

新增 Tuple/Array 的顺序 Iterator。Iterator 持有父值引用，`next()` 返回子值新引用并在结束时保持输出不变；未引入系统依赖、修改能力、格式字符串或序列化。

验证：普通全量 CTest `204/204`，Variant 相关 ASan/UBSan、导出和安装消费者 `11/11`，格式检查通过。ASan/UBSan 全量的 `node_static` 与 `node_shared` 仍因既有 `tests/test-node.c:118` 的 4 字节泄漏失败，本次未触碰 Node 模块。
