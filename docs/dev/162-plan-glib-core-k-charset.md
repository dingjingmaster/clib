# GLib core K.15 字符集查询计划

## 目标

增加当前 locale 和控制台字符集的最小查询接口。

## 公共契约

- `c_system_get_codeset(value)` 和 `c_system_get_console_charset(value)` 返回使用 `c_free()` 释放的名称副本。
- POSIX 返回 `nl_langinfo(CODESET)`；Windows 返回 `CP<number>` 形式的 code page 名称。
- 查询失败返回错误，失败不修改输出参数；接口不改变 locale 或控制台状态。

## 明确排除

- 不提供字符转换、别名统一、locale setter 或外部编码库适配。
