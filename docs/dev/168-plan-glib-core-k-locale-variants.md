# GLib core K.17 locale 变体计划

## 目标

增加 locale 字符串的确定性降级变体列表。

## 公共契约

- `c_system_get_locale_variants(locale, values, count)` 返回使用 `c_strv_free()` 释放的列表。
- 支持 `language[_territory][.codeset][@modifier]` 形式；组件按 GLib 顺序逐步移除。
- 输入字符串始终保留在结果中；空输入或参数无效返回 `EINVAL`，失败不修改输出参数。

## 明确排除

- 不解析非 X/Open 格式、不查别名、不改变 locale 或执行编码转换。
