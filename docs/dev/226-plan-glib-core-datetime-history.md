# Plan：DateTime/TimeZone 历史规则首轮对齐

## 步骤

| 步骤 | 内容 | 状态 |
|---|---|---|
| L2.1 | 时区对象抽象、UTC/固定偏移/命名 zoneinfo 规则查询 | 待开始 |
| L2.2 | DateTime Unix 转换、DST/歧义状态和 UTC 格式化 | 待开始 |
| L2.3 | 独立头、导出/安装消费者、全量门禁和提交 | 待开始 |

## 完成门禁

每一步独立提交；最终执行 Date/TimeZone 定向、全量 CTest、ASan/UBSan、TSan、Valgrind memory、format-check、导出和安装消费者。
