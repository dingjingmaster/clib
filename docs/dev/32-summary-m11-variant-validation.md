# M11 Variant 规范与模糊输入验证总结

新增确定性规范与模糊输入回归：512 个 xorshift 生成 Variant 的文本/二进制 round-trip、canonical 重编码比较、非法标签/溢出/截断/尾随数据语料，以及 65 层嵌套深度限制。

验证：普通全量 CTest `209/209`，Variant 相关静态/共享、头文件、导出、安装和 ASan/UBSan `16/16`，格式与依赖检查通过。测试不依赖外部 fuzz 框架或系统库。
