# GLib core K.22 旧式大小显示首切片

## 状态

已完成。

## 实现内容

- 新增 `c_format_size_for_display()`。
- 支持旧式 1024 进制 `KB` 到 `EB` 后缀和 byte 单复数。
- 与 `c_format_size_full()` 的十进制/IEC flags 语义保持独立。

## 验证

- Format 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
