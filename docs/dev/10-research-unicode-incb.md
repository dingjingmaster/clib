# M7 Unicode Indic Conjunct Break Research

## 路由结论

- 需求级别：L3
- 风险标签：public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 结论

Unicode 17.0.0 `DerivedCoreProperties.txt` 提供 `Indic_Conjunct_Break` 的 `Linker`、`Consonant` 和 `Extend` 范围；未列出的码点为 `None`。
将其生成为按码点排序的静态范围表，并通过 `c_unicode_indic_conjunct_break_class()` 暴露查询。

UAX #29 GB9c 规则实现为 `Consonant Extend* Linker Extend* × Consonant` 的固定状态机，与已有 GB9/GB9a 规则组合，不分配内存。
