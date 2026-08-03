# Research：Process owning reaper/process group

## 路由结论

| 字段 | 结论 |
|---|---|
| 需求级别 | L3 |
| 风险标签 | system, lifecycle, concurrency, public-contract, release |
| 验证范围 | Process 定向、多调用者并发、全量 CTest、ASan/UBSan、TSan、Valgrind memory、导出和安装消费者 |
| 记录级别 | 独立文档 |

## 基线与 GLib 对照

GLib 的 `g_spawn_async*()` 返回调用方负责关闭的 child pid；使用 child watch 时，
回收由 watch/等待路径负责，`g_spawn_close_pid()` 只关闭平台句柄，不把普通 spawn
对象隐式变成后台拥有者。Windows 与 POSIX 的 child handle、退出状态和 watch 机制也
不是同一底层模型。

clib 当前 `CProcess` 保存单个 pid/进程句柄，`wait*()` 是唯一回收入口，`free()` 要求
已回收；`CSource` child 只借用进程，不拥有或后台回收。已有 M14 调研确认直接修改
`free()`、`terminate()` 或 Child Source 会造成双重 wait、悬空句柄和管道生命周期竞态。

## 差距

- 没有“释放用户对象后仍由库负责 wait/close”的 owning process/reaper 对象。
- 没有把取消、终止、超时和后台回收组合成可验证状态机。
- 没有 POSIX process group 或 Windows Job Object 的显式 opt-in 生命周期。
- 没有定义 owning 对象与现有 shared wait、Child Source、管道 API 的组合边界。

## 推荐边界

首轮新增独立 `CProcessOwner` 公共对象，不改变 `CProcess` ABI 和既有 wait/free 语义：

1. owner 独占子进程回收权；`wait`、`wait_timeout`、`terminate` 和 `free` 均在 owner
   状态机上串行化，重复 free 安全返回 false。
2. owner 的 free 允许在运行中调用：先请求终止并等待有限的后台 reaper 收口；无法在
   当前平台保证收口时返回明确错误，不泄漏或静默放弃句柄。
3. 首轮不把 Child Source、管道句柄或普通 CProcess 自动转移给 owner；这些组合必须
   通过显式新 API 冻结后再支持。
4. POSIX group 和 Windows Job Object 使用显式 opt-in；公共层报告 capability 差异，
   不把 `killpg` 与 Job Object 强行宣称等价。

## Research 结论

L5 需要新建 owning object，而不是扩展既有 `CProcess` 的隐式 free 语义。先实现无管道
的 owning wait/reaper 生命周期，再独立实现 process group/job；每步都保留旧 Process
和 Child Source 的所有权契约。
