# GLib core K.11 程序名与应用名首切片

## 状态

已完成。

## 实现内容

- 新增程序名和应用名的拥有型 getter/setter。
- setter 复制输入并支持 `NULL` 清除；应用名未设置时回退程序名。
- 使用平台互斥保护进程内名称状态，保持空值和空字符串错误契约。

## 验证

- SystemInfo 静态/共享、独立头和导出测试通过。
- Linux 全量 CTest、ASan/UBSan、TSan、Valgrind、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
