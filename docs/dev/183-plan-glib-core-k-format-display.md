# GLib core K.22 旧式大小显示计划

## 目标

增加 GLib 旧式大小显示格式的兼容查询接口。

## 公共契约

- `c_format_size_for_display(size)` 返回使用 `c_free()` 释放的字符串。
- 1024 进制单位使用 `KB`、`MB`、`GB`、`TB`、`PB`、`EB`。
- 小于 1024 字节使用 `byte/bytes`，大单位使用一位小数和 UTF-8 不换行空格。

## 明确排除

- 不提供 flags、bit 单位、KiB 后缀或本地化格式。
