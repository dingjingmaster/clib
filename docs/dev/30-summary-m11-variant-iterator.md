# M11 Variant Iterator 阶段总结

新增 Tuple/Array 的顺序 Iterator。Iterator 持有父值引用，`next()` 返回子值新引用并在结束时保持输出不变；未引入系统依赖、修改能力、格式字符串或序列化。

验证：该阶段普通全量 CTest `204/204`，Variant 相关 ASan/UBSan、导出和安装消费者 `11/11`，格式检查通过。此前记录的 Node 测试泄漏已由 89 号任务确认是测试回调所有权错误并修正；当前 Linux 全量 CTest 为 `265/265`，ASan/UBSan 全量通过。
