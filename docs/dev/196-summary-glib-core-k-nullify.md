# GLib core K.26 指针清空首切片

## 状态

已完成。

## 实现内容

- 新增 `c_nullify_pointer()`。
- 接入 memory 公共头、导出白名单并增加不释放原指针测试。

## 验证

- Memory 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
