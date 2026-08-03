# GLib core K.8 system dirs 调研

## 状态

Research 完成，选择系统数据/配置目录列表查询首切片。

## 决策

- POSIX 使用 `XDG_DATA_DIRS`/`XDG_CONFIG_DIRS`，未设置或为空时分别回退 `/usr/local/share:/usr/share` 和 `/etc/xdg`。
- Windows 使用 `PROGRAMDATA`，缺失时使用平台约定的 `C:\\ProgramData`。
- 列表按环境变量顺序返回，调用方拥有每个字符串和向量。
- 查询不验证目录存在性，不创建目录，不缓存结果。
