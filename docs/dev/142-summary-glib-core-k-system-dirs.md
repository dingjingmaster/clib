# GLib core K.8 system dirs 首切片

## 状态

已完成。

## 实现内容

- 新增系统数据目录列表查询。
- 新增系统配置目录列表查询。
- POSIX 支持 XDG 变量和默认回退；Windows 使用 PROGRAMDATA 映射。
- 返回拥有型字符串向量，使用 `c_strv_free()` 释放。

## 验证

- SystemInfo 静态/共享、独立头、导出和安装消费者测试通过。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
