# Research：GLib core D.1 编码转换与 Unicode 首切片

## 现状

现有 core 已提供严格 UTF-8 校验/编解码、Unicode 17.0.0 属性查询、规范分解/组合与
NFD/NFC/NFKD/NFKC，以及不依赖 locale 的内置字符集转换。实现不暴露第三方运行时句柄。

## 契约边界

- UTF-8 只接受 Unicode 标量值，非法序列返回错误并报告偏移或保持输出原值。
- `c_charset_convert()` 处理固定内置编码集合、显式 UTF-16/32 端序和容量查询；不自动处理 BOM、locale 或平台代码页。
- Unicode 数据版本固定为 17.0.0；未覆盖属性使用各 API 约定的保守默认值。
- 输出缓冲区由调用方提供，容量不足报告所需长度；不增加隐式分配或隐式 NUL。

## 结论

D.1 已满足当前范围，不需要新增公共 API。更完整的 locale、ICU/平台编码后端和 Unicode 数据更新策略仍需独立版本化设计。
