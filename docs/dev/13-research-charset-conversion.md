# M7 基础字符集转换调研

## 结论

项目总体路线要求字符集转换提供内置基础编码和统一错误语义。当前切片选择不依赖平台 `iconv` 或 locale 的 Windows-1252、Windows-1251、ISO-8859-2、ISO-8859-5、ISO-8859-7、ISO-8859-9、ISO-8859-15 及 Unicode/单字节编码：ASCII、ISO-8859-1、UTF-8、UTF-16LE/BE 和 UTF-32LE/BE。

## 边界

ASCII 与 ISO-8859-1 按单字节映射到 Unicode 码点；UTF-8 使用现有严格校验和解码器；UTF-16/UTF-32 使用显式固定端序，不自动识别或生成 BOM。目标编码无法表示源码点返回 `EILSEQ`，容量不足返回 `ERANGE` 并报告所需字节数，参数无效返回 `EINVAL`。

其他本地代码页和平台 locale 依赖不在本切片内；Windows-1252 的未定义字节严格拒绝。
