# Plan：GVariant G4 Builder、Iterator、比较/hash/打印与 canonical

## 步骤

| 步骤 | 内容 | 状态 |
|---|---|---|
| G4.1 | Builder 类型驱动扩展与容器迭代器补齐 | 待开始 |
| G4.2 | equal/compare/hash/print 公共 API 与测试 | 待开始 |
| G4.3 | canonical 非法输入、深度/尺寸边界、fuzz 与发布门禁 | 待开始 |

## 完成门禁

每一步完成后更新状态并独立提交；最终执行 Variant 定向、全量 CTest、ASan/UBSan、TSan、Valgrind memory、format-check、导出和安装消费者。
