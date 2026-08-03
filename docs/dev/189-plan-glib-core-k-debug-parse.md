# GLib core K.24 调试选项解析计划

## 目标

增加 `g_parse_debug_string()` 对应的纯 C 调试选项位掩码解析接口。

## 公共契约

- `c_parse_debug_string(string, keys, count)` 返回组合后的 `uint32_t` 位掩码。
- `string == NULL` 返回 0；未知名称忽略；key 名称 ASCII 大小写不敏感。
- `all` 反选显式名称；`help` 输出支持名称并返回 0。
- 解析不分配内存，不修改输入、环境或全局状态。

## 明确排除

- 不支持 key 动态注册、数值参数、环境变量读取或配置文件解析。
