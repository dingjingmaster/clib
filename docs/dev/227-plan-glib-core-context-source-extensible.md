# Plan：MainContext/Source 可扩展模型

## 步骤

| 步骤 | 内容 | 状态 |
|---|---|---|
| L3.1 | 扩展 Source 回调接口、状态机和 Context 接线 | 待开始 |
| L3.2 | attach/detach、poll/ready time、跨线程 trigger 和生命周期测试 | 待开始 |
| L3.3 | 独立头、导出/安装消费者、全量并发门禁和提交 | 待开始 |

## 完成门禁

每一步独立提交；最终执行 Context/Source 定向、全量 CTest、ASan/UBSan、TSan、Valgrind memory、format-check、导出和安装消费者。
