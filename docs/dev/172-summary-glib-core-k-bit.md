# GLib core K.18 位工具首切片

## 状态

已完成。

## 实现内容

- 新增 `c_bit_nth_lsf()`、`c_bit_nth_msf()` 和 `c_bit_storage()`。
- 加入独立公共头、聚合头、静态/共享库、安装和导出白名单。
- 增加位扫描、存储宽度、独立头和安装链路测试。

## 验证

- Bit 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
