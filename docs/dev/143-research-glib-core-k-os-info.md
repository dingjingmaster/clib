# GLib core K.9 OS metadata 调研

## 状态

Research 完成，选择 os-release 键值查询首切片。

## 决策

- POSIX/Linux 从 `/etc/os-release` 读取，缺失时回退 `/usr/lib/os-release`。
- API 只查询调用方指定键，去除值的单层引号，不缓存，不把字符串解释为版本对象。
- Windows 等未验证平台暂返回 `ENOTSUP`，不伪造 OS 名称或版本。
- 不提供全局 metadata 缓存，不执行文件写入或环境修改。
