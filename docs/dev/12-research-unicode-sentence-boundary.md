# Unicode 句子边界调研

## 结论

本任务接入 Unicode 17.0.0 `SentenceBreakProperty.txt`，实现 UAX #29 Sentence_Break 查询和 UTF-8 下一句子边界迭代。项目继续采用静态范围表，不引入运行时 Unicode 依赖。

## 规则范围

实现覆盖 CRLF、段落分隔符、Extend/Format 忽略、ATerm 数字与缩写规则、终止符后的 Close/Sp 处理，以及 SB998/SB999 默认规则。

## 验证依据

本地 Unicode 数据目录提供 `SentenceBreakTest.txt`，作为逐行规范一致性测试输入。
