# GLib core K.6 用户目录计划

## 目标

扩展 SystemInfo 查询用户数据、配置和缓存目录。

## 公共契约

- `c_system_get_user_data_dir()`、`c_system_get_user_config_dir()`、`c_system_get_user_cache_dir()` 返回 `c_free()` 可释放副本。
- 环境变量非空时优先使用；POSIX 未设置时使用 HOME 下的稳定默认相对目录。
- 查询不创建目录、不保存全局缓存；输出失败时不修改输出参数。
- 缺少 HOME 且没有配置目录环境变量时返回 `ENOENT`。

## 明确排除

- 不实现 runtime/state 目录、系统目录数组、特殊用户目录解析、目录创建和缓存刷新。
