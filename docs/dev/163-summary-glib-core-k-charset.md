# GLib core K.15 字符集查询首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_codeset()` 和 `c_system_get_console_charset()`。
- POSIX 使用 `nl_langinfo(CODESET)`；Windows 使用 ANSI/console code page 名称。
- 返回拥有型字符串，不修改 locale，不执行字符转换。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
