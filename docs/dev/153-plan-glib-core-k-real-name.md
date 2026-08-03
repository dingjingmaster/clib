# GLib core K.12 真实用户名计划

## 目标

增加真实用户名的最小拥有型查询接口。

## 公共契约

- `c_system_get_real_name(value)` 成功时返回使用 `c_free()` 释放的副本。
- POSIX 优先使用 passwd GECOS 首字段；无有效 GECOS 时回退 `pw_name`。
- Windows 映射 `USERNAME`；查询失败或账户不存在时返回错误，失败不修改输出参数。

## 明确排除

- 不缓存结果、不修改系统账户数据、不进行网络目录查询或 locale 转换。
