# Plan：GVariant G2 Maybe 与 Variant 包装

## 目标

在不改变既有 ABI 枚举顺序和引用语义的前提下，增加 Maybe/Variant 包装、空 Maybe、子值访问、迭代和 clib canonical round-trip。

## 步骤

| 步骤 | 内容 | 状态 |
|---|---|---|
| G2.1 | 枚举、构造/读取、空 Maybe、深度限制和子值访问 | 待开始 |
| G2.2 | 文本/二进制编解码、静态/共享和错误原子性测试 | 待开始 |
| G2.3 | 独立头、聚合头、导出/安装消费者、全量门禁和提交 | 待开始 |

## 完成门禁

G2.1–G2.3 每一步完成后更新状态；最终执行 Variant 定向、全量 CTest、ASan/UBSan、TSan、Valgrind memory、format-check、导出和安装消费者，并独立提交。
