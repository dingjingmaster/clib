# M10 显式 Locale 复数规则阶段总结

新增无分配 `c_plural_index()`，覆盖常用单形式、二形式和 Slavic/Czech/Polish 三形式规则；不依赖系统 locale 或 gettext。未知语言回退为 `n == 1` 单数、其他复数。
