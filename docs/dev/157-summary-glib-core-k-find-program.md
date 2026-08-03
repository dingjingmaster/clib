# GLib core K.13 PATH 程序查找首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_find_program_in_path()`。
- 支持显式路径、PATH 顺序查找、空项当前目录和平台默认 PATH。
- POSIX 检查普通可执行文件，Windows 检查普通文件；返回拥有型路径。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
