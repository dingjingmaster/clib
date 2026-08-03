# GLib core K.23 字符集判定首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_charset()`。
- 复用 codeset 查询并返回 UTF-8 布尔判定。
- 增加独立输出和公共导出测试。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
