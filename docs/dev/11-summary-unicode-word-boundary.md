# M7 Unicode Word Boundary Summary

## 结果

- 新增 `CUnicodeWordBreakClass` 和 `c_unicode_word_break_class()`。
- 接入 Unicode 17.0.0 Word_Break 静态范围表。
- 新增无分配 `c_utf8_word_next()`，覆盖 UAX #29 WB3–WB3d、WB4、WB5–WB13b、WB15–WB16 与 WB999。

## 验证

- clang-format 格式检查通过。
- CMake 构建通过。
- Unicode 17.0.0 `WordBreakTest.txt` 规范扫描通过：`failures=0`。
- CTest 全量通过：150/150。
- 独立头、精确导出和安装消费者包含在全量验证中。

## 残余风险

- 句分词和非 Linux 平台仍待验证。
- 大型文本上的批量边界扫描基准尚未建立。
