# M7 Unicode Grapheme_Cluster_Break Research

## 路由结论

- 需求级别：L3
- 风险标签：public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 结论

当前仓库已完成 Unicode 17.0.0 属性查询、大小写映射和正规化；M7 剩余的分词范围尚无公共 API。
本次先落地 `Grapheme_Cluster_Break` 属性查询，作为后续 UAX #29 字素簇边界算法的稳定数据基础，不在本次引入完整分词状态机。

本机 `/usr/share/unicode-data/auxiliary/GraphemeBreakProperty.txt` 明确标注为 Unicode 17.0.0，数据按项目现有方式转换为只读 C 范围表；不引入 ICU、libunistring 或其他运行时依赖。

## 边界与取舍

- 新增 `CUnicodeGraphemeBreakClass` 和 `c_unicode_grapheme_break_class()`。
- 未显式列出的码点返回 `C_UNICODE_GRAPHEME_BREAK_OTHER`。
- 覆盖 Unicode 17.0.0 的 CR、LF、Control、Extend、ZWJ、Regional_Indicator、Prepend、SpacingMark 及 Hangul L/V/T/LV/LVT 类别。
- 本次不实现完整 UAX #29 边界迭代、不增加动态内存、不依赖 locale 或第三方库。
- 数据许可证与来源沿用 Unicode UCD 17.0.0；发布前仍需完成统一数据来源/生成流程审计。
