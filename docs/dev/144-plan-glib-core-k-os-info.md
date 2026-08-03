# GLib core K.9 OS metadata 计划

## 目标

增加从平台 OS metadata 文件查询键值的最小接口。

## 公共契约

- `c_system_get_os_info(key, value)` 返回调用方拥有的字符串副本。
- key 不能为空，不能包含 `=` 或换行；缺失键返回 `ENOENT`。
- Linux/POSIX 读取 os-release 文件并去除一层单/双引号；不承诺完整 shell 转义解释。
- 不支持的平台返回 `ENOTSUP`；失败时不修改输出参数。

## 明确排除

- 不实现 OS metadata 缓存、版本比较、发行版识别、写入或全局刷新。
