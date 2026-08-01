# M9 Bookmark 内存 XBEL 计划

## 契约

- 输入和输出为 UTF-8；URI 通过现有 RFC 3986 解析器校验。
- `load()` 采用临时对象，Markup 或语义错误不会破坏原对象。
- 标题和描述支持 XML 预定义实体的编码与解码。
- 不访问文件系统、网络或系统 XML/Bookmark 运行时。

## 验证

覆盖静态/共享测试、独立头、导出、安装消费、格式检查、全量 CTest 和 ASan/UBSan 定向测试。
