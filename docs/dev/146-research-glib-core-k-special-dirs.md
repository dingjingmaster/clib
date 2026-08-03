# GLib core K.10 XDG 特殊用户目录调研

## 状态

Research 完成，选择 `user-dirs.dirs` 查询首切片。

## 决策

- POSIX/Linux 从用户配置目录下的 `user-dirs.dirs` 查询八个固定名称：`DESKTOP`、`DOCUMENTS`、`DOWNLOAD`、`MUSIC`、`PICTURES`、`PUBLICSHARE`、`TEMPLATES` 和 `VIDEOS`。
- 只解析 `XDG_<NAME>_DIR="..."` 形式，支持 `$HOME` 和 `$HOME/` 前缀展开；返回调用方拥有的路径副本。
- 配置缺失或目标名称未配置返回 `ENOENT`；未知名称返回 `EINVAL`；未支持平台返回 `ENOTSUP`。
- 每次调用重新读取配置，不缓存、不创建目录、不验证路径存在性、不修改环境或配置文件。

## 明确排除

- 不实现任意变量展开、shell 语法解释、目录监视、缓存刷新和图形桌面平台专用 API。
