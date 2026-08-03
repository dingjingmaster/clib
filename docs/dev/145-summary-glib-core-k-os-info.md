# GLib core K.9 OS metadata 首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_os_info()`。
- Linux/POSIX 读取 `/etc/os-release`，缺失时回退 `/usr/lib/os-release`。
- 查询指定键并返回去除外层引号的拥有型值。
- 不缓存、不修改文件、不解析版本语义。

## 验证

- SystemInfo 静态/共享、独立头、导出和安装消费者测试通过。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
