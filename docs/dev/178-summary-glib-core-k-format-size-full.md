# GLib core K.20 完整大小格式化首切片

## 状态

已完成。

## 实现内容

- 新增 `C_FORMAT_SIZE_IEC_UNITS`、`C_FORMAT_SIZE_BITS` 和 `c_format_size_full()`。
- `c_format_size()` 复用 full 接口默认十进制字节格式。
- 增加 IEC、bit、未知 flags 和溢出边界测试。

## 验证

- Format 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
