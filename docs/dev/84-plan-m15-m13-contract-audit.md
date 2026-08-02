# M15 与 M13 契约审计计划

## 执行计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| 1 | 固化 M15 Source/Context 生命周期、回调、自销毁、attach/detach 和公平性边界 | 源码/头文件/现有测试审计 | 完成 |
| 2 | 增加同优先级 Source FIFO 和显式优先级排序规范测试 | Source 静态/共享定向测试 | 完成 |
| 3 | 固化 M13 Channel、文件并发、文件通知、异步 I/O 和时区策略 | M13 源码、头文件、历史 Research/Plan 交叉审计 | 完成 |
| 4 | 更新矩阵、core 模块文档、索引和总开发文档 | 文档一致性检查、`git diff --check` | 完成 |
| 5 | 运行 Linux 验证并提交相关变更 | TSan/ASan/UBSan、Valgrind、全量 CTest、格式和静态分析 | 完成 |

## 最小修改边界

- 允许修改：M15 Source 测试、M13 契约文档、能力矩阵、core 模块/索引/总开发文档、当前 Research/Plan/Summary。
- 不修改：公共 ABI、第三方源码、跨平台/远端 CI、Source/Context 实现逻辑，除非规范测试发现已有正向契约被破坏。
- 明确不实现：回调内 Source 自销毁、Context 持有 Source 的隐式所有权、attach/detach、跨 Context 迁移、公平性老化、非阻塞/异步 Channel、文件通知。
