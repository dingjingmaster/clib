# GLib core K.7 runtime/state 目录计划

## 目标

增加用户 runtime/state 目录拥有型查询。

## 契约

- `c_system_get_user_runtime_dir()` 和 `c_system_get_user_state_dir()` 返回 `c_free()` 可释放副本。
- POSIX runtime 缺少 `XDG_RUNTIME_DIR` 时返回 `ENOENT`，不伪造 `/tmp` 或 HOME 路径。
- POSIX state 使用 XDG 环境变量或 HOME 默认回退；Windows 使用平台目录映射。
- 输出失败时不修改输出参数。

## 排除项

- 不创建目录、不实现权限检查、system dirs 数组或特殊用户目录解析。
