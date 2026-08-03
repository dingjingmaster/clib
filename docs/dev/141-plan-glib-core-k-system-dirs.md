# GLib core K.8 system dirs 计划

## 目标

增加系统数据目录和系统配置目录的拥有型列表查询。

## 公共契约

- `c_system_get_system_data_dirs()` 和 `c_system_get_system_config_dirs()` 返回 `c_strv_free()` 可释放的字符串向量。
- POSIX 使用冒号分隔，Windows 使用分号分隔；空环境变量使用默认列表。
- 目录只按文本返回，不执行存在性检查、排序或规范化。
- 输出参数无效返回 `EINVAL`，分配失败不修改输出参数。

## 明确排除

- 不实现目录创建、目录权限检查、用户特殊目录和系统目录缓存刷新。
