# GLib core K.16 语言环境名称计划

## 目标

增加当前语言环境名称列表的最小公共查询接口。

## 公共契约

- `c_system_get_language_names(values, count)` 返回使用 `c_strv_free()` 释放的列表。
- 环境变量按 `LANGUAGE`、`LC_ALL`、`LC_MESSAGES`、`LANG` 优先级选择；未设置任何变量返回 `ENOENT`。
- 语言名称按冒号拆分并保持原始顺序；失败不修改输出参数。

## 明确排除

- 不缓存、不修改环境或 locale，不实现语言回退、翻译查找和 locale 变体推导。
