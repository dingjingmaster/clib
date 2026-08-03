# M12–M15 高级能力矩阵

> 当前约束：先不执行 Windows/macOS/Android 验证；不因矩阵项直接扩展公共 ABI。

| 里程碑 | 已完成 | 已明确禁止/不支持 | 内部已有行为但公共契约未承诺 | 确实需要新 API | 暂不实现 | 当前证据 |
|---|---|---|---|---|---|---|
| M12 线程与线程池 | `CThread` create/join/free、超时 join；`CThreadPool` close/join/free、pending、取消、超时 join、优先级 FIFO；push/close 和 cancel_pending/worker 并发；opt-in 任务结果回调、首个失败查询、运行中首个失败快照、opt-in 全部错误集合 | close/free 与其他操作并发、强制取消、detach、隐式后台回收 | 多调用者 join、任务回调重入等未定义组合 | — | worker 动态伸缩 | 205 全部错误集合首切片完成；普通/TSan/ASan/UBSan 全量 CTest 301/301，Valgrind 10/10 |
| M13 系统与 I/O 基础 | 时间/时区、环境、路径、文件、原子写、目录、映射、同步 Channel、借用式 Poll/IO Source、PathBuf 规范化 | Channel 跨线程共享、未定义的非阻塞语义 | 同路径并发文件操作顺序、平台时区数据库具体更新时机 | 文件变化通知、独立 readiness watcher、completion I/O | 非阻塞/异步 I/O、文件变化通知、时区数据更新策略 | F.7 PathBuf normalize 已完成；211 已确认 watcher 所有权、取消和平台句柄模型仍需独立设计；212 已确认历史时区/DST 数据后端未冻结 |
| M14 进程 | spawn、环境、stdin/stdout/stderr 管道、wait、共享等待/共享超时、terminate、运行状态查询；terminate/wait、terminate/is_running 并发和管道读超时/关闭/退出竞态 | wait/wait_timeout/is_running 与 shared wait 混用并发、free 与其他操作并发 | 关闭后具体平台 errno、共享等待失败后的重试时序 | 异步管道、独立 owning reaper | 取消与所有权组合、默认后台回收、进程组/作业控制 | 210 已确认 POSIX process group/Windows Job Object 需要独立 owning 设计；既有共享等待门禁仍为普通/ASan/UBSan/TSan 全量 CTest 301/301，Valgrind 10/10 |
| M15 Context/Loop/Source | Context 投递/优先级/超时迭代；Loop quit/超时；Idle、Timer、周期 Timer、Signal、I/O、Child、Source 优先级和同优先级 FIFO；跨线程销毁期间回调完成同步；周期回调不重入；并发 destroy 唯一成功 | 回调内 destroy、attach/detach、跨 Context 迁移、依赖隐式 Source 所有权 | 公平性/优先级饥饿上限、复杂生命周期下的内部调度顺序 | 若未来需要安全迁移或共享所有权，需独立生命周期 API | 公平性保证、attach/detach、跨 Context 迁移、引用计数公共 ABI | TSan/ASan/UBSan 定向各 4/4，Valgrind 0 errors，Linux 全量 CTest 265/265 |

## 当前结论

- 本轮先补 M15 生命周期与并发边界测试，不新增公共函数或改变 ABI；并修复了
  跨线程销毁周期 Source 时 callback mutex/condition 提前销毁的竞态。
- `CContext` 是调用方拥有对象，现有契约要求所有 Source 先 destroy，再 free
  Context；跨越该边界的安全所有权模型尚未定义。
- 如果后续规范测试暴露稳定缺口，单独创建对应 Research/Plan，再设计最小 API。
