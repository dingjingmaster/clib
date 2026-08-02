# GLib core K.6 用户目录调研

## 状态

Research 完成，选择数据、配置和缓存目录查询首切片。

## 决策

- POSIX 优先使用 `XDG_DATA_HOME`、`XDG_CONFIG_HOME`、`XDG_CACHE_HOME`，未设置时分别回退到 HOME 下的 `.local/share`、`.config`、`.cache`。
- Windows 映射到 `APPDATA` 和 `LOCALAPPDATA`。
- 所有结果返回拥有型副本，不创建目录、不缓存路径、不修改环境。
- XDG runtime、state、system dirs 和 Desktop/Documents 等特殊目录暂不实现。
