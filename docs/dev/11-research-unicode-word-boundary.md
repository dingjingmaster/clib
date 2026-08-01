# M7 Unicode Word Boundary Research

## 路由结论

- 需求级别：L3
- 风险标签：public-contract, performance-critical, release
- 验证范围：模块或关键链路
- 记录级别：独立文档

## 结论

Unicode 17.0.0 `WordBreakProperty.txt` 提供 Word_Break 静态属性；未列出的码点为 `Other`。
本切片增加 `c_unicode_word_break_class()` 和无分配 `c_utf8_word_next()`，覆盖 UAX #29 WB3–WB3d、WB4、WB5–WB13b、WB15–WB16 与 WB999。

实现通过保存前两个有效 Word_Break 类别、Regional Indicator 奇偶状态和必要的下一有效码点前瞻，处理 Extend/Format/ZWJ 忽略规则及 MidLetter/MidNum 夹心规则。
