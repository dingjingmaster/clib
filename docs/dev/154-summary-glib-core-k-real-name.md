# GLib core K.12 真实用户名首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_real_name()`。
- POSIX 读取当前 uid 的 passwd GECOS 首字段并回退账户名。
- Windows 使用 `USERNAME` 映射；结果始终为调用方拥有副本。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
