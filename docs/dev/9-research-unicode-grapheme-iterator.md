# M7 Unicode Grapheme Iterator Research

## 路由结论

- 需求级别：L3
- 风险标签：public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 结论

在已有 Grapheme_Cluster_Break 与 Extended_Pictographic 数据基础上，增加一个无分配的 UTF-8 Extended Grapheme Cluster 下一边界 API。
本切片覆盖 UAX #29 的 CRLF、控制符、Hangul、Extend/ZWJ、SpacingMark、Prepend、Extended_Pictographic ZWJ 和 Regional Indicator 规则。

Indic Conjunct Break（GB9c）需要额外的 Unicode 17.0.0 DerivedCoreProperties 数据，已在后续独立切片接入；当前 API 契约明确记录该演进边界。
