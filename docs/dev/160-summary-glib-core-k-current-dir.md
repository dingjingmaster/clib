# GLib core K.14 当前工作目录首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_current_dir()`。
- POSIX 使用动态缓冲区调用 `getcwd()`，Windows 使用 `GetCurrentDirectoryA()`。
- 返回拥有型路径，不缓存、不改变当前目录。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
