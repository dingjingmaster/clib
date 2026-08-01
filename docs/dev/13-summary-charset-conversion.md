# M7 基础字符集转换总结

## 已完成

- 增加 `CCharsetEncoding`，支持 ASCII、ISO-8859-1、ISO-8859-2、ISO-8859-5、ISO-8859-7、ISO-8859-9、ISO-8859-15、UTF-8、UTF-16LE/BE、UTF-32LE/BE、Windows-1252 和 Windows-1251。
- 增加 `c_charset_convert()`，支持容量查询、严格错误语义和无 locale 转换。
- 接入安装头、聚合头、构建目标、格式检查和公共符号导出。

## 验证

- ASCII/ISO-8859-1/UTF-8 定向边界测试通过。
- 格式检查、全量构建和 CTest 150/150 通过。
