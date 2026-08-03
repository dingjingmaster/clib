# GLib core K.25 有界格式化首切片

## 状态

已完成。

## 实现内容

- 新增 `c_vsnprintf()` 和 `c_snprintf()`。
- 支持截断、长度测量、NUL 终止和参数错误保护。
- 接入格式模块导出测试。

## 验证

- Format 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
