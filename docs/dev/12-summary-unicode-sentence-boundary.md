# Unicode 句子边界总结

## 已完成

- 接入 Unicode 17.0.0 Sentence_Break 2930 个静态范围。
- 增加 `c_unicode_sentence_break_class()` 查询接口。
- 增加 `c_utf8_sentence_next()` 句子边界迭代接口。
- 补充公共符号导出和 UTF-8/Unicode 单元测试。

## 验证

- `SentenceBreakTest.txt`：`failures=0`。
- Linux CMake/CTest：全量通过。
