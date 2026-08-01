# M7 Unicode Grapheme Iterator Summary

## 结果

- 新增 `c_utf8_grapheme_next()`，从合法 UTF-8 码点起始偏移返回下一个 Extended Grapheme Cluster 结束偏移。
- 复用现有 UTF-8 解码、`Grapheme_Cluster_Break` 和 `Extended_Pictographic` 查询，不分配内存。
- 覆盖 UAX #29 的 CRLF、控制符、Hangul、Extend/ZWJ、SpacingMark、Prepend、Extended_Pictographic ZWJ 和 Regional Indicator 规则。
- GB9c（Indic Conjunct Break）已在后续切片接入；当前 API 仍不包含未来版本可能新增的 UAX #29 规则。
- Unicode 17.0.0 `GraphemeBreakTest.txt` 规范扫描已在 GB9c 切片完成并通过，当前 Extended Grapheme Cluster 实现覆盖该版本测试规则。

## 验证

- clang-format 格式检查通过。
- CMake 构建通过。
- CTest 全量通过：150/150。
- 独立头、导出检查和安装消费者包含在全量验证中。

## 风险审视

- `public-contract`：新增 API 已接入公共头、聚合头、导出表和安装消费者。
- `performance-critical`：实现为线性扫描、固定局部状态、无堆分配；尚未建立大型文本基准。
- `release`：Linux 发布验证通过；非 Linux 平台仍待验证。
