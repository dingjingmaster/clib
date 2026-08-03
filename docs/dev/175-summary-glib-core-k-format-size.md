# GLib core K.19 字节大小格式化首切片

## 状态

已完成。

## 实现内容

- 新增 `c_format_size()`。
- 支持 bytes、kB、MB、GB、TB、PB、EB 十进制单位和固定一位小数。
- 接入格式模块、导出白名单并增加边界测试。

## 验证

- Format 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
