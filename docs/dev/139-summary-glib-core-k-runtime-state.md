# GLib core K.7 runtime/state 目录首切片

## 状态

已完成。

## 实现内容

- 新增用户 runtime 目录查询。
- 新增用户 state 目录查询。
- POSIX runtime 无默认回退，state 回退到 HOME 下 `.local/state`。
- Windows runtime/state 分别映射临时目录和 LOCALAPPDATA。

## 验证

- SystemInfo 静态/共享、独立头、导出和安装消费者测试通过。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
