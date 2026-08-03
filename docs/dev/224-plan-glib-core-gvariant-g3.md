# Plan：GVariant G3 Dictionary、固定数组与 lookup

## 步骤

| 步骤 | 内容 | 状态 |
|---|---|---|
| G3.1 | Entry/Dictionary/Fixed Array 类型、所有权和空容器元数据 | 待开始 |
| G3.2 | lookup、迭代、文本/二进制编解码和失败原子性 | 待开始 |
| G3.3 | 独立头、导出/安装消费者、全量门禁和提交 | 待开始 |

## 完成门禁

每一步完成后更新状态；最终执行 Variant 定向、全量 CTest、ASan/UBSan、TSan、Valgrind memory、format-check、导出和安装消费者，并独立提交。
