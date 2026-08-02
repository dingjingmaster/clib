# M11 Variant 序列化阶段总结

新增无系统依赖的 Variant canonical 文本/二进制编解码，覆盖 Boolean、int64、uint64、UTF-8 String、Tuple 和同质 Array；文本使用类型标签/长度前缀，二进制使用 `CVB1` 和小端定宽字段。解析限制嵌套深度，失败释放中间引用并返回错误偏移。

验证：普通全量 CTest `207/207`，Variant/序列化定向 ASan/UBSan、头文件、导出和安装消费者 `14/14`，格式和依赖检查通过。全量 clang-tidy 被仓库既有多模块告警阻断，未扩大范围修复；未执行 ASan 全量回归，此前全量 sanitizer 已知存在与本次无关的 Node 泄漏。
