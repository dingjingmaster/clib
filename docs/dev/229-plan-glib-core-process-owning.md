# Plan：Process owning reaper/process group

## 路由结论

| 字段 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | system, lifecycle, concurrency, public-contract, release |
| 验证范围 | Process 关键链路；最终扩展到全量 CTest、ASan/UBSan、TSan、Valgrind、格式、静态、导出和安装消费者 |
| 记录级别 | 独立文档 |

## 最小修改边界

- 允许修改 `src/core/process.h/c`、Process 测试、导出/安装接线和 229 文档。
- 只新增独立 `CProcessOwner` ABI；不得修改既有 `CProcess` 字段布局、spawn、wait/free、
  pipe 或 Child Source 借用语义。
- 不引入第三方依赖，不创建全局 reaper 线程；每个 owner 的生命周期必须可观察、可释放。
- process group/Job Object 仅在显式 opt-in API 中实现；未验证的平台返回 ENOTSUP。

## 执行步骤

| 步骤 | 修改内容 | 验证方式 | 状态 |
|---|---|---|---|
| L5.1 | Research：冻结 owning object、后台回收、终止/超时和旧 API 隔离 | GLib spawn/child watch、现有 Process 状态机和平台能力审查 | 完成 |
| L5.2 | `CProcessOwner` 无管道 owning spawn/wait/free 状态机 | 正常退出、运行中 free、重复 free、wait/free 竞态和退出码 | 待开始 |
| L5.3 | POSIX process group 与 Windows Job Object 显式 capability/API 首切片 | group/job 创建失败、后代终止、退出码、句柄关闭和平台 ENOTSUP | 待开始 |
| L5.4 | owner 与取消、超时、Child Source/管道组合边界收口 | TSan、ASan/UBSan、Valgrind、全量 CTest、导出/安装和静态检查 | 待开始 |

## 完成门禁

每个 L5.2–L5.4 步骤独立提交。旧 `CProcess` 全部回归必须通过；新增 owner 必须证明
free/后台回收无悬空句柄、wait 只发生一次，且在未支持的平台明确报告能力不足。
