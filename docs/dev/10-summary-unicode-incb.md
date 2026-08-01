# M7 Unicode Indic Conjunct Break Summary

## 结果

- 新增 `CUnicodeIndicConjunctBreakClass` 和 `c_unicode_indic_conjunct_break_class()`。
- 接入 Unicode 17.0.0 `Indic_Conjunct_Break` 静态范围表。
- `c_utf8_grapheme_next()` 已覆盖 GB9c：`Consonant Extend* Linker Extend* × Consonant`。
- 查询和边界迭代均为有界范围搜索与固定局部状态，不分配内存。
- 修正并覆盖连续 Linker（连续 Virama）场景；本机 Unicode 17.0.0 `GraphemeBreakTest.txt` 规范用例全部通过。

## 验证

- clang-format 格式检查通过。
- CMake 构建通过。
- CTest 全量通过：150/150。
- Unicode 17.0.0 GraphemeBreakTest 规范扫描通过：`failures=0`。
- 独立头、精确导出和安装消费者包含在全量验证中。

## 残余风险

- Linux 发布链路已验证；非 Linux 平台仍待验证。
- 大型文本上的字素簇扫描基准尚未建立。
