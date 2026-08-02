# GLib core K.5 系统信息查询首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_user_name()`。
- 新增 `c_system_get_home_dir()`。
- 新增 `c_system_get_temp_dir()`。
- 新增 `c_system_get_host_name()`。
- 所有结果均为调用方拥有副本，不保留全局缓存。

## 验证

- SystemInfo 静态/共享、独立头、导出和安装消费者测试通过。
- 覆盖四类查询和 NULL 输出参数。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
