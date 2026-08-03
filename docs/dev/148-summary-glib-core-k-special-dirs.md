# GLib core K.10 XDG 特殊用户目录首切片

## 状态

已完成。

## 实现内容

- 新增 `c_system_get_user_special_dir()`。
- 支持八个固定 XDG 特殊目录名称，读取 `user-dirs.dirs` 并展开 `$HOME` 前缀。
- 支持 `XDG_CONFIG_HOME` 为空/未设置时回退 `$HOME/.config`。
- 保持无缓存、无目录创建、无环境修改和失败不覆盖输出参数的契约。

## 验证

- SystemInfo 静态/共享、独立头、导出和安装消费者测试通过。
- Linux ASan/UBSan、TSan、Valgrind、全量 CTest、format-check 和 analyze 纳入回归。
- Windows/macOS/Android 和远端 CI 不在本次验证范围内。
