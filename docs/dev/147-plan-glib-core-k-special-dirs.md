# GLib core K.10 XDG 特殊用户目录计划

## 目标

增加从 XDG `user-dirs.dirs` 查询常用特殊用户目录的最小公共接口。

## 公共契约

- `c_system_get_user_special_dir(name, value)` 返回调用方使用 `c_free()` 释放的路径副本。
- `name` 仅接受八个固定大写名称；未知名称返回 `EINVAL`。
- POSIX/Linux 使用 `XDG_CONFIG_HOME`，为空或未设置时回退到 `$HOME/.config`。
- 配置值去除一层双引号；仅展开值开头的 `$HOME` 或 `$HOME/`，其他内容按字面返回。
- 配置文件或指定项缺失返回 `ENOENT`；失败时不修改输出参数。

## 明确排除

- 不新增目录创建、缓存、刷新通知、任意环境变量展开或 Windows 特殊目录映射。
