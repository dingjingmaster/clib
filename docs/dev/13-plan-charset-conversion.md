# M7 基础字符集转换计划

1. 增加 `CCharsetEncoding` 与 `c_charset_convert()` 公共接口。
2. 实现 ASCII、ISO-8859-1、ISO-8859-2、ISO-8859-5、ISO-8859-7、ISO-8859-9、ISO-8859-15、UTF-8、UTF-16LE/BE、UTF-32LE/BE、Windows-1252、Windows-1251 的双向解码/编码和两遍容量计算。
3. 接入 CMake、聚合头、安装头和精确导出检查。
4. 增加可表示性、非法输入、容量不足、空输入和三种编码互转测试。
5. 更新 README、core 模块文档和开发索引，完成格式、构建与 CTest 验证。
