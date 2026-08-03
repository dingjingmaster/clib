# GLib core K.23 字符集判定计划

## 目标

补齐 `g_get_charset()` 的副本所有权和 UTF-8 判定能力。

## 公共契约

- `c_system_get_charset(value, isUtf8)` 同时返回字符集副本和 UTF-8 判定。
- `value` 使用 `c_free()` 释放；参数无效返回 `EINVAL`；底层查询失败时不修改输出参数。
- UTF-8 判定只匹配明确约定的三个名称，不做模糊 alias 归一化。

## 明确排除

- 不增加字符集转换、locale setter、静态借用输出或系统数据库依赖。
