# GLib core K.16 语言环境名称首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_language_names()`。
- 按环境变量优先级获取语言名称，并按冒号拆分返回拥有型列表。
- 保持无缓存、无环境修改和原始顺序契约。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
