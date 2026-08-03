# GLib core K.21 大小格式化输出 flags 首切片

## 状态

已完成。

## 实现内容

- 增加 long、only value、only unit 三个格式 flags。
- 校验互斥组合并支持与 IEC/bit flags 组合。
- 增加精确值、单位、长格式和非法组合测试。

## 验证

- Format 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
