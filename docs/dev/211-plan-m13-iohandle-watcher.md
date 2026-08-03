# M13 IOHandle 与 watcher 计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| 1 | 审计 CChannel、CPollFd、I/O Source 和平台句柄边界 | 源码、测试、模块文档审查 | 完成 |
| 2 | 冻结 readiness/completion、句柄所有权、取消和回调线程模型 | Research 文档 | 完成 |
| 3 | 判断是否能在现有 ABI 上增加最小 watcher | 跨平台生命周期风险评估 | 完成：延期 |
| 4 | 实现并验证公共 API | 不执行；等待独立 watcher 设计 | 不适用 |

本记录不改变代码和 ABI。
