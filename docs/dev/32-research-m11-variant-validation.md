# M11 Variant 规范与模糊输入验证调研

序列化首切片已经覆盖正常 round-trip；剩余风险集中在 canonical 稳定性、边界整数、非法截断输入和递归深度。采用固定规范向量加确定性 xorshift 生成器，验证过程可重复、无需外部 fuzz 框架，也不改变公共 ABI。
