# GLib core K.7 runtime/state 目录调研

## 状态

Research 完成，冻结 runtime/state 的平台边界。

## 决策

- POSIX runtime 只接受非空 `XDG_RUNTIME_DIR`，没有安全默认值时返回 `ENOENT`。
- POSIX state 使用非空 `XDG_STATE_HOME`，未设置时回退到 HOME 下 `.local/state`。
- Windows runtime 使用临时目录，state 使用 LOCALAPPDATA。
- 查询不创建目录、不缓存、不修改环境；结果由调用方释放。
