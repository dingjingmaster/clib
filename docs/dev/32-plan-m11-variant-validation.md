# M11 Variant 规范与模糊输入验证计划

- 为文本格式增加六种类型、极值整数、嵌套 Tuple/Array 的 canonical 向量。
- 使用确定性随机 Variant 生成器执行文本/二进制 round-trip 和 canonical 重编码比较。
- 覆盖空输入、非法标签、数字溢出、截断、尾随数据、混合 Array 和最大嵌套深度。
- 仅新增测试和文档，不修改公共实现或引入 fuzz/system 依赖。

执行状态：已完成。全量 CTest 209/209、Variant 定向 ASan/UBSan 16/16、格式、导出、安装消费者和依赖检查通过。
