# M14 进程组与作业控制计划

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| 1 | 审计 POSIX process group 与 Windows Job Object 能力 | 平台实现和现有 spawn 生命周期审查 | 完成 |
| 2 | 冻结组所有权、后代范围、终止、退出码和 wait/free 组合 | Research 文档 | 完成 |
| 3 | 判断是否能保持默认 spawn/terminate ABI | 跨平台风险评估 | 完成：延期 |
| 4 | 实现并验证公共 API | 不执行；等待独立 owning group/job 设计 | 不适用 |

本记录不改变代码和 ABI。
