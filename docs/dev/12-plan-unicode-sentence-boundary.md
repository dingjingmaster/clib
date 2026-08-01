# Unicode 句子边界计划

1. 生成 Unicode 17.0.0 Sentence_Break 静态范围表。
2. 增加 `CUnicodeSentenceBreakClass` 和 `c_unicode_sentence_break_class()`。
3. 增加无分配的 `c_utf8_sentence_next()`，覆盖 UAX #29 句子边界规则。
4. 接入导出检查、单元测试、模块文档与变更索引。
5. 使用 `SentenceBreakTest.txt`、CMake 构建和 CTest 完成验证。
