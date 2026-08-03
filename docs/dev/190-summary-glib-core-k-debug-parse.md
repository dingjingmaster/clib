# GLib core K.24 调试选项解析首切片

## 状态

已完成。

## 实现内容

- 新增 `CDebugKey` 和 `c_parse_debug_string()`。
- 支持多种分隔符、大小写不敏感 key、`all` 反选和 `help` 输出。
- 接入聚合头、静态/共享库、安装、独立头和导出测试。

## 验证

- Debug 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
