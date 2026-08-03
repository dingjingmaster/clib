# GLib core K.15 字符集查询调研

## 状态

Research 完成，选择 codeset 与控制台字符集查询首切片。

## 决策

- POSIX 从当前 C locale 的 `nl_langinfo(CODESET)` 获取 codeset；控制台字符集复用该结果。
- Windows 使用系统 ANSI code page，控制台优先使用 `GetConsoleOutputCP()`，无控制台时回退系统 code page。
- 返回调用方拥有的名称副本，不执行编码转换、不修改 locale。

## 明确排除

- 不实现字符集别名规范化、locale 变更、代码页转换或 ICU/libiconv 依赖。
